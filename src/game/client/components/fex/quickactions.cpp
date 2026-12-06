// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "quickactions.h"

#include "quickactions_plan.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/graphics.h>
#include <engine/map.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/render.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>

CQuickActions::CQuickActions()
{
	OnReset();
}

const char *CQuickActions::WhenName(int When)
{
	if(When == 0)
		return "always";
	if(When & WHEN_INGAME)
		return "ingame";
	if(When & WHEN_SPEC_TEAM)
		return "spec_team";
	if(When & WHEN_SPECTATE)
		return "spectate";
	if(When & WHEN_TEAM)
		return "team";
	return "always";
}

static void WhenToString(int When, char *pOut, int OutSize)
{
	pOut[0] = '\0';
	if(When == 0)
	{
		str_copy(pOut, "always", OutSize);
		return;
	}
	if(When & CQuickActions::WHEN_INGAME)
		str_append(pOut, "ingame ", OutSize);
	if(When & CQuickActions::WHEN_TEAM)
		str_append(pOut, "team ", OutSize);
	if(When & CQuickActions::WHEN_SPEC_TEAM)
		str_append(pOut, "spec_team ", OutSize);
	if(When & CQuickActions::WHEN_SPECTATE)
		str_append(pOut, "spectate ", OutSize);
}

void CQuickActions::AddError(const char *pMessage) const
{
	char aBuf[512];
	str_format(aBuf, sizeof(aBuf), "%s%s%s", m_BuildAction.m_aLabel[0] ? m_BuildAction.m_aLabel : "<action>", ": ", pMessage);
	Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
}

int CQuickActions::FindAction(const char *pLabel) const
{
	for(size_t i = 0; i < m_vActions.size(); i++)
		if(str_comp(m_vActions[i].m_aLabel, pLabel) == 0)
			return (int)i;
	return -1;
}

int CQuickActions::FindToggle(const char *pName) const
{
	for(size_t i = 0; i < m_vToggles.size(); i++)
		if(str_comp(m_vToggles[i].m_aName, pName) == 0)
			return (int)i;
	return -1;
}

bool CQuickActions::EnsureToggle(const char *pName)
{
	if(pName[0] == '\0')
		return true;
	if(FindToggle(pName) >= 0)
		return true;
	if((int)m_vToggles.size() >= MAX_TOGGLES)
	{
		AddError("too many toggles");
		return false;
	}
	SToggle Toggle;
	str_copy(Toggle.m_aName, pName);
	m_vToggles.push_back(Toggle);
	return true;
}

void CQuickActions::ConBegin(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	const char *pLabel = pResult->GetString(0);
	if(pLabel[0] == '\0')
	{
		pThis->AddError("empty action label");
		return;
	}
	if(pThis->FindAction(pLabel) >= 0)
	{
		pThis->AddError("duplicate action label");
		return;
	}
	if((int)pThis->m_vActions.size() >= MAX_ACTIONS)
	{
		pThis->AddError("too many quick actions");
		return;
	}

	pThis->m_Building = true;
	pThis->m_BuildAction = SAction();
	str_copy(pThis->m_BuildAction.m_aLabel, pLabel);
	pThis->m_BuildAction.m_CooldownMs = g_Config.m_FexQaCooldownMs;
}

void CQuickActions::ConColor(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	str_copy(pThis->m_BuildAction.m_aColor, pResult->GetString(0));
}

void CQuickActions::ConIcon(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	str_copy(pThis->m_BuildAction.m_aIcon, pResult->GetString(0));
}

void CQuickActions::ConWhen(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	int When = 0;
	for(int i = 0; i < pResult->NumArguments(); i++)
	{
		const char *pArg = pResult->GetString(i);
		if(str_comp(pArg, "ingame") == 0)
			When |= WHEN_INGAME;
		else if(str_comp(pArg, "team") == 0)
			When |= WHEN_TEAM;
		else if(str_comp(pArg, "spec_team") == 0)
			When |= WHEN_SPEC_TEAM;
		else if(str_comp(pArg, "spectate") == 0)
			When |= WHEN_SPECTATE;
		else if(str_comp(pArg, "always") != 0)
			pThis->AddError("unknown when clause (ingame|team|spec_team|spectate|always)");
	}
	pThis->m_BuildAction.m_When = When;
}

void CQuickActions::ConMinPlayers(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	const int Value = pResult->GetInteger(0);
	if(Value < 0 || Value > MAX_CLIENTS)
	{
		pThis->AddError("min_players out of range");
		return;
	}
	pThis->m_BuildAction.m_MinPlayers = Value;
}

void CQuickActions::ConToggle(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	const char *pName = pResult->GetString(0);
	if(!pThis->EnsureToggle(pName))
		return;
	str_copy(pThis->m_BuildAction.m_aToggle, pName);
}

void CQuickActions::ConConfirm(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	const char *pValue = pResult->GetString(0);
	if(str_comp(pValue, "destructive") == 0)
		pThis->m_BuildAction.m_Confirm = true;
	else if(str_comp(pValue, "ordinary") == 0)
		pThis->m_BuildAction.m_Confirm = false;
	else
		pThis->AddError("confirm must be ordinary or destructive");
}

void CQuickActions::ConFeedback(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	const char *pValue = pResult->GetString(0);
	if(str_comp(pValue, "off") == 0)
		pThis->m_BuildAction.m_Feedback = 0;
	else if(str_comp(pValue, "echo") == 0)
		pThis->m_BuildAction.m_Feedback = 1;
	else if(str_comp(pValue, "toast") == 0)
		pThis->m_BuildAction.m_Feedback = 2;
	else
		pThis->AddError("feedback must be off, echo or toast");
}

void CQuickActions::ConCooldown(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	const int Value = pResult->GetInteger(0);
	if(Value < 0 || Value > 2000)
	{
		pThis->AddError("cooldown out of range (0-2000)");
		return;
	}
	pThis->m_BuildAction.m_CooldownMs = Value;
}

void CQuickActions::ConStep(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	if((int)pThis->m_BuildAction.m_vSteps.size() >= MAX_STEPS)
	{
		pThis->AddError("too many steps (max 32)");
		return;
	}
	SStep Step;
	str_copy(Step.m_aLine, pResult->GetString(0));
	pThis->m_BuildAction.m_vSteps.push_back(Step);
}

void CQuickActions::ConStepHold(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	if((int)pThis->m_BuildAction.m_vSteps.size() >= MAX_STEPS)
	{
		pThis->AddError("too many steps (max 32)");
		return;
	}
	SStep Step;
	str_copy(Step.m_aLine, pResult->GetString(0));
	Step.m_Hold = true;
	pThis->m_BuildAction.m_vSteps.push_back(Step);
}

void CQuickActions::ConStepIf(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	if((int)pThis->m_BuildAction.m_vSteps.size() >= MAX_STEPS)
	{
		pThis->AddError("too many steps (max 32)");
		return;
	}
	const char *pToggleName = pResult->GetString(0);
	if(!pThis->EnsureToggle(pToggleName))
		return;
	SStep Step;
	str_copy(Step.m_aToggle, pToggleName);
	str_copy(Step.m_aLine, pResult->GetString(1));
	pThis->m_BuildAction.m_vSteps.push_back(Step);
}

void CQuickActions::ConStepDelay(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
		return;
	const int Value = pResult->GetInteger(0);
	if(Value < 0 || Value > 60000)
	{
		pThis->AddError("step delay out of range (0-60000)");
		return;
	}
	if(!pThis->m_BuildAction.m_vSteps.empty())
		pThis->m_BuildAction.m_vSteps.back().m_DelayMs += Value;
	else
		pThis->AddError("step_delay without a preceding step");
}

void CQuickActions::ConEnd(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->m_Building)
	{
		pThis->AddError("end without begin");
		return;
	}
	pThis->m_Building = false;
	if(pThis->m_BuildAction.m_vSteps.empty())
	{
		pThis->AddError("action has no steps");
		return;
	}
	pThis->m_vActions.push_back(pThis->m_BuildAction);
}

bool CQuickActions::AddAction(const char *pLabel, const char *pLine)
{
	if(pLabel[0] == '\0' || pLine[0] == '\0')
		return false;
	if(FindAction(pLabel) >= 0 || (int)m_vActions.size() >= MAX_ACTIONS)
		return false;
	SAction Action;
	str_copy(Action.m_aLabel, pLabel);
	str_copy(Action.m_aColor, "00C8FF");
	Action.m_CooldownMs = g_Config.m_FexQaCooldownMs;
	SStep Step;
	str_copy(Step.m_aLine, pLine);
	Action.m_vSteps.push_back(Step);
	m_vActions.push_back(Action);
	return true;
}

bool CQuickActions::UpdateAction(int Index, const char *pLabel, const char *pLine, int CooldownMs, int When)
{
	if(Index < 0 || Index >= (int)m_vActions.size())
		return false;
	if(pLabel[0] == '\0' || pLine[0] == '\0')
		return false;
	const int Duplicate = FindAction(pLabel);
	if(Duplicate >= 0 && Duplicate != Index)
		return false;

	SAction &Action = m_vActions[Index];
	str_copy(Action.m_aLabel, pLabel);
	Action.m_CooldownMs = std::clamp(CooldownMs, 0, 60000);
	Action.m_When = When;
	if(Action.m_vSteps.empty())
	{
		SStep Step;
		str_copy(Step.m_aLine, pLine);
		Action.m_vSteps.push_back(Step);
	}
	else
		str_copy(Action.m_vSteps[0].m_aLine, pLine);
	m_vPending.clear();
	return true;
}

void CQuickActions::ConOneLiner(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	const char *pLabel = pResult->GetString(0);
	const char *pCommand = pResult->GetString(1);
	if(pLabel[0] == '\0' || pCommand[0] == '\0')
		return;
	if(pThis->FindAction(pLabel) >= 0)
	{
		char aBuf[256];
		str_format(aBuf, sizeof(aBuf), "duplicate action label \"%s\"", pLabel);
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
		return;
	}
	SAction Action;
	str_copy(Action.m_aLabel, pLabel);
	str_copy(Action.m_aColor, "00C8FF");
	Action.m_CooldownMs = g_Config.m_FexQaCooldownMs;
	SStep Step;
	str_copy(Step.m_aLine, pCommand);
	Action.m_vSteps.push_back(Step);
	pThis->m_vActions.push_back(Action);
}

void CQuickActions::ConState(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	if(!pThis->EnsureToggle(pResult->GetString(0)))
		return;
	const int Index = pThis->FindToggle(pResult->GetString(0));
	if(Index >= 0)
		pThis->m_vToggles[Index].m_On = pResult->GetInteger(1) != 0;
}

void CQuickActions::ConList(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	char aBuf[256];
	str_format(aBuf, sizeof(aBuf), "%d quick actions", (int)pThis->m_vActions.size());
	pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
	for(const SAction &Action : pThis->m_vActions)
	{
		str_format(aBuf, sizeof(aBuf), "  %-24s %2d steps  when=%s  toggle=%s%s",
			Action.m_aLabel, (int)Action.m_vSteps.size(), WhenName(Action.m_When),
			Action.m_aToggle[0] ? Action.m_aToggle : "-", Action.m_Confirm ? "  confirm" : "");
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
	}
}

void CQuickActions::ConRun(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	pThis->RunAction(pResult->GetString(0), false);
}

void CQuickActions::ConSimulate(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	std::string Out;
	if(!pThis->RunAction(pResult->GetString(0), true, &Out))
		return;
	pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "--- simulate ---");
	const char *pLine = Out.c_str();
	while(pLine && *pLine)
	{
		const char *pEnd = str_find(pLine, "\n");
		char aBuf[MAX_STEP];
		if(pEnd)
		{
			str_truncate(aBuf, sizeof(aBuf), pLine, (int)(pEnd - pLine));
			pLine = pEnd + 1;
		}
		else
		{
			str_copy(aBuf, pLine);
			pLine = nullptr;
		}
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
	}
	pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "--- end ---");
}

void CQuickActions::ConExport(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	const int Index = pThis->FindAction(pResult->GetString(0));
	if(Index < 0)
	{
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "unknown action");
		return;
	}
	char aBuf[MAX_STEP * 2];
	auto Print = [&](const char *pFormat, const char *pA, const char *pB = nullptr) {
		if(pB)
			str_format(aBuf, sizeof(aBuf), pFormat, pA, pB);
		else
			str_format(aBuf, sizeof(aBuf), pFormat, pA);
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
	};
	const SAction &Action = pThis->m_vActions[Index];
	char aEscaped[MAX_STEP * 2];
	char *pDst = aEscaped;
	str_escape(&pDst, Action.m_aLabel, aEscaped + sizeof(aEscaped));
	Print("quickaction_begin \"%s\"", aEscaped);
	Print("  color %s", Action.m_aColor);
	char aWhen[64];
	WhenToString(Action.m_When, aWhen, sizeof(aWhen));
	Print("  when %s", aWhen);
	for(const SStep &Step : Action.m_vSteps)
	{
		pDst = aEscaped;
		str_escape(&pDst, Step.m_aLine, aEscaped + sizeof(aEscaped));
		if(Step.m_aToggle[0])
			Print("  step_if %s \"%s\"", Step.m_aToggle, aEscaped);
		else if(Step.m_Hold)
			Print("  step \"%s\" hold", aEscaped);
		else
			Print("  step \"%s\"", aEscaped);
		if(Step.m_DelayMs)
		{
			char aNum[16];
			str_format(aNum, sizeof(aNum), "%d", Step.m_DelayMs);
			Print("  step_delay %s", aNum);
		}
	}
	Print("quickaction_end", "");
}

void CQuickActions::ConImportBindwheel(IConsole::IResult *pResult, void *pUserData)
{
	static_cast<CQuickActions *>(pUserData)->ImportBindwheel();
}

void CQuickActions::ConRemoveAll(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	pThis->m_vActions.clear();
	pThis->m_vPending.clear();
	pThis->m_vToggles.clear();
	pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "all quick actions removed");
}

void CQuickActions::ConRelease(IConsole::IResult *pResult, void *pUserData)
{
	static_cast<CQuickActions *>(pUserData)->ReleaseHeld();
}

void CQuickActions::OnConsoleInit()
{
	IConfigManager *pConfigManager = Kernel()->RequestInterface<IConfigManager>();
	if(pConfigManager)
		pConfigManager->RegisterCallback(ConfigSaveCallback, this, ConfigDomain::TCLIENT);

	Console()->Register("quickaction", "s[label] s[command]", CFGFLAG_CLIENT, ConOneLiner, this, "Add a one-line quick action");
	Console()->Register("quickaction_begin", "s[label]", CFGFLAG_CLIENT, ConBegin, this, "Start a quick action block");
	Console()->Register("quickaction_color", "s[color]", CFGFLAG_CLIENT, ConColor, this, "Quick action colour");
	Console()->Register("quickaction_icon", "s[icon]", CFGFLAG_CLIENT, ConIcon, this, "Quick action icon name");
	Console()->Register("quickaction_when", "r[clauses]", CFGFLAG_CLIENT, ConWhen, this, "Quick action conditions");
	Console()->Register("quickaction_min_players", "i[count]", CFGFLAG_CLIENT, ConMinPlayers, this, "Minimum player count");
	Console()->Register("quickaction_toggle", "s[name]", CFGFLAG_CLIENT, ConToggle, this, "Declare a toggle owned by the action");
	Console()->Register("quickaction_confirm", "s[ordinary|destructive]", CFGFLAG_CLIENT, ConConfirm, this, "Confirmation class");
	Console()->Register("quickaction_feedback", "s[off|echo|toast]", CFGFLAG_CLIENT, ConFeedback, this, "Feedback mode");
	Console()->Register("quickaction_cooldown", "i[ms]", CFGFLAG_CLIENT, ConCooldown, this, "Cooldown between runs");
	Console()->Register("quickaction_step", "s[line]", CFGFLAG_CLIENT, ConStep, this, "Add a step");
	Console()->Register("quickaction_step_hold", "s[line]", CFGFLAG_CLIENT, ConStepHold, this, "Add a press/release step");
	Console()->Register("quickaction_step_if", "s[toggle] s[line]", CFGFLAG_CLIENT, ConStepIf, this, "Add a conditional step");
	Console()->Register("quickaction_step_delay", "i[ms]", CFGFLAG_CLIENT, ConStepDelay, this, "Delay after the last step");
	Console()->Register("quickaction_end", "", CFGFLAG_CLIENT, ConEnd, this, "Finish a quick action block");
	Console()->Register("quickaction_state", "s[name] i[on]", CFGFLAG_CLIENT, ConState, this, "Restore a toggle state");
	Console()->Register("quickaction_list", "", CFGFLAG_CLIENT, ConList, this, "List quick actions");
	Console()->Register("quickaction_run", "s[label]", CFGFLAG_CLIENT, ConRun, this, "Run a quick action");
	Console()->Register("quickaction_simulate", "s[label]", CFGFLAG_CLIENT, ConSimulate, this, "Print the resolved lines without running them");
	Console()->Register("quickaction_export", "s[label]", CFGFLAG_CLIENT, ConExport, this, "Print a paste-ready action");
	Console()->Register("quickaction_import_bindwheel", "", CFGFLAG_CLIENT, ConImportBindwheel, this, "Import every bindwheel entry as a one-line action");
	Console()->Register("quickaction_remove_all", "", CFGFLAG_CLIENT, ConRemoveAll, this, "Remove all quick actions");
	Console()->Register("quickaction_release", "", CFGFLAG_CLIENT, ConRelease, this, "Release held +commands");
}

void CQuickActions::OnUpdate()
{
	if(m_vPending.empty())
		return;
	const int64_t Now = time_get();
	for(size_t i = 0; i < m_vPending.size();)
	{
		if(m_vPending[i].m_Due > Now)
		{
			i++;
			continue;
		}
		const SPending Pending = m_vPending[i];
		m_vPending.erase(m_vPending.begin() + i);
		ExecuteStep(Pending.m_Line, Pending.m_Hold, false, nullptr);
	}
}

void CQuickActions::OnReset()
{
	m_vPending.clear();
	m_vHeld.clear();
	m_Building = false;
	m_WheelActive = false;
	m_WheelAnim = 0.0f;
	m_WheelMouse = vec2(0.0f, 0.0f);
	m_ConfirmIndex = -1;
	m_ConfirmUntil = 0;
}

void CQuickActions::OnRelease()
{
	m_WheelActive = false;
	ReleaseHeld();
}

bool CQuickActions::CanRun(const SAction &Action) const
{
	if(!g_Config.m_FexQaEnable)
		return false;
	const int64_t Cooldown = (int64_t)(Action.m_CooldownMs > 0 ? Action.m_CooldownMs : g_Config.m_FexQaCooldownMs) * time_freq() / 1000;
	if(Action.m_LastRun != 0 && time_get() - Action.m_LastRun < Cooldown)
		return false;

	if(Action.m_When & WHEN_INGAME)
	{
		if(Client()->State() != IClient::STATE_ONLINE || GameClient()->m_Snap.m_LocalClientId < 0)
			return false;
	}
	if(Action.m_MinPlayers > 0 && GameClient()->m_Snap.m_NumPlayers < Action.m_MinPlayers)
		return false;
	if(Action.m_When & (WHEN_TEAM | WHEN_SPEC_TEAM | WHEN_SPECTATE))
	{
		const int Team = GameClient()->m_Snap.m_pLocalInfo ? GameClient()->m_Snap.m_pLocalInfo->m_Team : -1;
		if((Action.m_When & WHEN_TEAM) && Team != 0 && Team != 1 && Team != 2)
			return false;
		if((Action.m_When & (WHEN_SPEC_TEAM | WHEN_SPECTATE)) && Team != -1)
			return false;
	}
	return true;
}

bool CQuickActions::RunAction(int Index, bool Simulate, std::string *pOut)
{
	if(Index < 0 || Index >= (int)m_vActions.size())
		return false;
	SAction &Action = m_vActions[Index];
	if(!CanRun(Action))
	{
		if(!Simulate)
			Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "conditions not met or cooldown active");
		return false;
	}
	if(!Simulate && g_Config.m_FexQaConfirm && Action.m_Confirm)
	{
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "action requires confirmation");
		return false;
	}

	if(Action.m_aToggle[0])
	{
		const int ToggleIndex = FindToggle(Action.m_aToggle);
		if(ToggleIndex >= 0)
			m_vToggles[ToggleIndex].m_On = !m_vToggles[ToggleIndex].m_On;
	}
	if(!Simulate)
		Action.m_LastRun = time_get();

	QuickActionsPlan::SContext Context;
	const int LocalId = GameClient()->m_Snap.m_LocalClientId;
	Context.m_pName = LocalId >= 0 ? GameClient()->m_aClients[LocalId].m_aName : g_Config.m_PlayerName;
	Context.m_pClan = LocalId >= 0 ? GameClient()->m_aClients[LocalId].m_aClan : g_Config.m_PlayerClan;
	const IMap *pMap = GameClient()->Map();
	Context.m_pMap = pMap && pMap->IsLoaded() ? pMap->BaseName() : "";
	Context.m_Team = GameClient()->m_Snap.m_pLocalInfo ? GameClient()->m_Snap.m_pLocalInfo->m_Team : -1;
	Context.m_NumPlayers = GameClient()->m_Snap.m_NumPlayers;

	QuickActionsPlan::SAction PlanAction;
	PlanAction.m_MinPlayers = Action.m_MinPlayers;
	for(const SStep &Step : Action.m_vSteps)
	{
		QuickActionsPlan::SStep Planned;
		Planned.m_Line = Step.m_aLine;
		Planned.m_Toggle = Step.m_aToggle;
		Planned.m_Hold = Step.m_Hold;
		Planned.m_DelayMs = Step.m_DelayMs;
		PlanAction.m_vSteps.push_back(Planned);
	}
	QuickActionsPlan::SState State;
	for(const SToggle &Toggle : m_vToggles)
		State.m_Toggles[Toggle.m_aName] = Toggle.m_On;

	const auto IsCommand = [this](const std::string &Token) {
		return Console()->GetCommandInfo(Token.c_str(), -1, false) != nullptr;
	};
	std::vector<QuickActionsPlan::SPlannedStep> vPlanned;
	std::string Error;
	const bool Ok = QuickActionsPlan::Plan(PlanAction, Context, State, g_Config.m_FexQaSafeMode != 0, IsCommand, vPlanned, &Error);
	if(!Error.empty())
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", Error.c_str());

	int64_t Due = 0;
	const int64_t Now = time_get();
	for(const auto &Planned : vPlanned)
	{
		Due += Planned.m_DelayMs;
		if(Simulate || Due == 0)
		{
			if(!ExecuteStep(Planned.m_Line, Planned.m_Hold, Simulate, pOut))
				return false;
			continue;
		}
		SPending Pending;
		Pending.m_Line = Planned.m_Line;
		Pending.m_Hold = Planned.m_Hold;
		Pending.m_Due = Now + Due * time_freq() / 1000;
		m_vPending.push_back(Pending);
	}
	return Ok;
}

bool CQuickActions::RunAction(const char *pLabel, bool Simulate, std::string *pOut)
{
	const int Index = FindAction(pLabel);
	if(Index < 0)
	{
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "unknown action");
		return false;
	}
	return RunAction(Index, Simulate, pOut);
}

bool CQuickActions::ExecuteStep(const std::string &Line, bool Hold, bool Simulate, std::string *pOut)
{
	if(Line.empty())
		return true;
	if(Simulate)
	{
		if(pOut)
		{
			*pOut += Line;
			*pOut += '\n';
		}
		return true;
	}
	if(g_Config.m_FexQaFeedback != 0)
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", Line.c_str());
	if(Hold && Line[0] == '+')
		m_vHeld.push_back(Line);
	Console()->ExecuteLine(Line.c_str(), IConsole::CLIENT_ID_UNSPECIFIED);
	return true;
}

void CQuickActions::ReleaseHeld()
{
	for(const std::string &Line : m_vHeld)
	{
		if(Line.size() < 2 || Line[0] != '+')
			continue;
		std::string Release = "-" + Line.substr(1);
		Console()->ExecuteLine(Release.c_str(), IConsole::CLIENT_ID_UNSPECIFIED);
	}
	m_vHeld.clear();
}

void CQuickActions::ImportBindwheel()
{
	int Imported = 0;
	for(const CBindWheel::CBind &Bind : GameClient()->m_BindWheel.m_vBinds)
	{
		if(Bind.m_aName[0] == '\0' || Bind.m_aCommand[0] == '\0')
			continue;
		if(FindAction(Bind.m_aName) >= 0 || (int)m_vActions.size() >= MAX_ACTIONS)
			continue;
		SAction Action;
		str_copy(Action.m_aLabel, Bind.m_aName);
		Action.m_CooldownMs = g_Config.m_FexQaCooldownMs;
		SStep Step;
		str_copy(Step.m_aLine, Bind.m_aCommand);
		Action.m_vSteps.push_back(Step);
		m_vActions.push_back(Action);
		Imported++;
	}
	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "imported %d bindwheel entries", Imported);
	Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
}

void CQuickActions::ConfigSaveCallback(IConfigManager *pConfigManager, void *pUserData)
{
	auto *pThis = static_cast<CQuickActions *>(pUserData);
	char aBuf[MAX_STEP * 2];
	char aEscaped[MAX_STEP * 2];
	for(const SAction &Action : pThis->m_vActions)
	{
		char *pDst = aEscaped;
		str_escape(&pDst, Action.m_aLabel, aEscaped + sizeof(aEscaped));
		str_format(aBuf, sizeof(aBuf), "quickaction_begin \"%s\"", aEscaped);
		pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		str_format(aBuf, sizeof(aBuf), "quickaction_color %s", Action.m_aColor);
		pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		if(Action.m_When)
		{
			char aWhen[64];
			WhenToString(Action.m_When, aWhen, sizeof(aWhen));
			str_format(aBuf, sizeof(aBuf), "quickaction_when %s", aWhen);
			pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		}
		if(Action.m_MinPlayers)
		{
			str_format(aBuf, sizeof(aBuf), "quickaction_min_players %d", Action.m_MinPlayers);
			pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		}
		if(Action.m_aToggle[0])
		{
			str_format(aBuf, sizeof(aBuf), "quickaction_toggle %s", Action.m_aToggle);
			pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		}
		if(Action.m_Confirm)
			pConfigManager->WriteLine("quickaction_confirm destructive", ConfigDomain::TCLIENT);
		for(const SStep &Step : Action.m_vSteps)
		{
			pDst = aEscaped;
			str_escape(&pDst, Step.m_aLine, aEscaped + sizeof(aEscaped));
			if(Step.m_aToggle[0])
				str_format(aBuf, sizeof(aBuf), "quickaction_step_if %s \"%s\"", Step.m_aToggle, aEscaped);
			else if(Step.m_Hold)
				str_format(aBuf, sizeof(aBuf), "quickaction_step_hold \"%s\"", aEscaped);
			else
				str_format(aBuf, sizeof(aBuf), "quickaction_step \"%s\"", aEscaped);
			pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
			if(Step.m_DelayMs)
			{
				str_format(aBuf, sizeof(aBuf), "quickaction_step_delay %d", Step.m_DelayMs);
				pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
			}
		}
		pConfigManager->WriteLine("quickaction_end", ConfigDomain::TCLIENT);
	}
	if(g_Config.m_FexQaStatePersist)
	{
		for(const SToggle &Toggle : pThis->m_vToggles)
		{
			str_format(aBuf, sizeof(aBuf), "quickaction_state %s %d", Toggle.m_aName, Toggle.m_On ? 1 : 0);
			pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		}
	}
}
bool CQuickActions::HasTextFocus() const
{
	return GameClient()->m_Chat.IsActive() || GameClient()->m_GameConsole.IsActive() || GameClient()->m_Menus.IsActive();
}

std::vector<int> CQuickActions::FilteredPalette() const
{
	std::vector<int> vOut;
	char aNeedle[64];
	str_copy(aNeedle, m_aPaletteSearch);
	for(char &c : aNeedle)
		c = (char)tolower((unsigned char)c);
	for(int i = 0; i < (int)m_vActions.size(); i++)
	{
		const SAction &Action = m_vActions[i];
		char aHaystack[MAX_STEP + MAX_LABEL] = "";
		str_append(aHaystack, Action.m_aLabel);
		for(const SStep &Step : Action.m_vSteps)
		{
			str_append(aHaystack, " ");
			str_append(aHaystack, Step.m_aLine);
		}
		for(char &c : aHaystack)
			c = (char)tolower((unsigned char)c);
		if(aNeedle[0] == 0 || str_find_nocase(aHaystack, aNeedle) != nullptr)
			vOut.push_back(i);
	}
	return vOut;
}

void CQuickActions::Activate(int Index)
{
	if(Index < 0 || Index >= (int)m_vActions.size())
		return;
	const SAction &Action = m_vActions[Index];
	if(g_Config.m_FexQaConfirm && Action.m_Confirm)
	{
		if(m_ConfirmIndex == Index && time_get() < m_ConfirmUntil)
		{
			m_ConfirmIndex = -1;
			RunAction(Index, false);
			m_WheelActive = false;
			m_PaletteActive = false;
			return;
		}
		m_ConfirmIndex = Index;
		m_ConfirmUntil = time_get() + 2 * time_freq();
		return;
	}
	RunAction(Index, false);
	m_WheelActive = false;
	m_PaletteActive = false;
}

void CQuickActions::FillRect(const CUIRect &Rect, const ColorRGBA &Color)
{
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(Color);
	IGraphics::CQuadItem Item(Rect.x, Rect.y, Rect.w, Rect.h);
	Graphics()->QuadsDrawTL(&Item, 1);
	Graphics()->QuadsEnd();
}

bool CQuickActions::OnInput(const IInput::CEvent &Event)
{
	if(!g_Config.m_FexQaEnable || HasTextFocus())
		return false;
	if(Event.m_Flags & IInput::FLAG_PRESS && Event.m_Key == KEY_ESCAPE)
	{
		if(m_WheelActive || m_PaletteActive)
		{
			m_WheelActive = false;
			m_PaletteActive = false;
			return true;
		}
		return false;
	}

	if(m_PaletteActive)
	{
		if(Event.m_Flags & IInput::FLAG_TEXT)
		{
			str_append(m_aPaletteSearch, Event.m_aText, sizeof(m_aPaletteSearch));
			m_PaletteSelected = 0;
			return true;
		}
		if(Event.m_Flags & IInput::FLAG_PRESS)
		{
			const std::vector<int> vFiltered = FilteredPalette();
			if(Event.m_Key == KEY_BACKSPACE)
			{
				const int Len = str_length(m_aPaletteSearch);
				if(Len > 0)
					m_aPaletteSearch[Len - 1] = 0;
				return true;
			}
			if(Event.m_Key == KEY_DOWN && !vFiltered.empty())
			{
				m_PaletteSelected = (m_PaletteSelected + 1) % (int)vFiltered.size();
				return true;
			}
			if(Event.m_Key == KEY_UP && !vFiltered.empty())
			{
				m_PaletteSelected = (m_PaletteSelected + (int)vFiltered.size() - 1) % (int)vFiltered.size();
				return true;
			}
			if(Event.m_Key == KEY_RETURN && !vFiltered.empty())
			{
				Activate(vFiltered[std::clamp(m_PaletteSelected, 0, (int)vFiltered.size() - 1)]);
				return true;
			}
		}
		return true;
	}

	const int WheelKey = Input()->FindKeyByName(g_Config.m_FexQaWheelKey);
	const int PaletteKey = Input()->FindKeyByName(g_Config.m_FexQaPaletteKey);
	const int HotbarKey = Input()->FindKeyByName(g_Config.m_FexQaHotbarKey);
	if(!(Event.m_Flags & IInput::FLAG_PRESS) || (Event.m_Flags & IInput::FLAG_REPEAT))
		return false;

	if(WheelKey > 0 && Event.m_Key == WheelKey)
	{
		m_WheelActive = !m_WheelActive;
		m_PaletteActive = false;
		m_WheelPage = 0;
		m_WheelSelected = -1;
		m_WheelMouse = vec2(0.0f, 0.0f);
		m_ConfirmIndex = -1;
		if(m_WheelActive)
			m_WheelAnim = 0.0f;
		return true;
	}
	if(PaletteKey > 0 && Event.m_Key == PaletteKey)
	{
		m_PaletteActive = !m_PaletteActive;
		m_WheelActive = false;
		m_aPaletteSearch[0] = '\0';
		m_PaletteSelected = 0;
		return true;
	}
	if(HotbarKey > 0 && Event.m_Key == HotbarKey)
	{
		m_HotbarVisible = !m_HotbarVisible;
		return true;
	}
	if(m_WheelActive)
	{
		if(Event.m_Key == KEY_LEFT && m_WheelPage > 0)
		{
			m_WheelPage--;
			return true;
		}
		if(Event.m_Key == KEY_RIGHT && (m_WheelPage + 1) * 8 < (int)m_vActions.size())
		{
			m_WheelPage++;
			return true;
		}
	}
	if(m_WheelActive || m_HotbarVisible)
	{
		int Slot = -1;
		if(Event.m_Key >= KEY_1 && Event.m_Key <= KEY_9)
			Slot = Event.m_Key - KEY_1;
		else if(Event.m_Key == KEY_0)
			Slot = 9;
		if(Slot >= 0)
		{
			const int Index = m_WheelActive ? m_WheelPage * 8 + Slot : Slot;
			if(Index < (int)m_vActions.size())
			{
				Activate(Index);
				return true;
			}
		}
	}
	return false;
}

bool CQuickActions::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(!m_WheelActive)
		return false;
	Ui()->ConvertMouseMove(&x, &y, CursorType);
	m_WheelMouse += vec2(x, y);
	return true;
}

void CQuickActions::RenderWheel()
{
	static const auto EaseInOut = [](float t) -> float {
		if(t <= 0.0f)
			return 0.0f;
		if(t >= 1.0f)
			return 1.0f;
		return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2) / 2.0f;
	};

	const bool Animate = g_Config.m_TcAnimateWheelTime > 0 && CAnimations::Enabled() && !CAnimations::Off() && !CAnimations::ReducedMotion();
	const float AnimationTime = Animate ? (float)g_Config.m_TcAnimateWheelTime / 1000.0f : 0.0f;
	if(AnimationTime <= 0.0f)
		m_WheelAnim = m_WheelActive ? 1.0f : 0.0f;
	else if(m_WheelActive)
		m_WheelAnim = std::min(1.0f, m_WheelAnim + Client()->RenderFrameTime() / AnimationTime);
	else
		m_WheelAnim = std::max(0.0f, m_WheelAnim - Client()->RenderFrameTime() * 3.0f / AnimationTime);
	if(!m_WheelActive && m_WheelAnim <= 0.0f)
		return;

	const float Phase = EaseInOut(std::clamp(m_WheelAnim, 0.0f, 1.0f));
	Ui()->MapScreen();
	const CUIRect Screen = *Ui()->Screen();
	const vec2 Center = Screen.Center();
	const float Radius = 140.0f;
	const float Limit = Radius + 30.0f;

	if(length(m_WheelMouse) > Limit)
		m_WheelMouse = normalize(m_WheelMouse) * Limit;

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.0f, 0.0f, 0.0f, 0.45f * Phase);
	Graphics()->DrawCircle(Center.x, Center.y, Limit * Phase, 64);
	Graphics()->SetColor(0.91f, 0.16f, 0.22f, 0.10f * Phase);
	Graphics()->DrawCircle(Center.x, Center.y, Radius * Phase, 64);
	Graphics()->QuadsEnd();

	const int Count = (int)m_vActions.size();
	int Pages = (Count + 7) / 8;
	if(Pages < 1)
		Pages = 1;
	m_WheelPage = std::clamp(m_WheelPage, 0, Pages - 1);
	const int First = m_WheelPage * 8;
	const int Visible = std::min(8, Count - First);
	const float Step = 2.0f * pi / 8.0f;

	m_WheelSelected = -1;
	if(Visible > 0 && length(m_WheelMouse) > Radius * 0.28f)
	{
		float MouseAngle = angle(m_WheelMouse) + pi / 2.0f;
		if(MouseAngle < 0.0f)
			MouseAngle += 2.0f * pi;
		const int Hover = std::clamp((int)(MouseAngle / Step + 0.5f), 0, Visible - 1);
		m_WheelSelected = First + Hover;
		if(Ui()->MouseButtonClicked(0))
			Activate(First + Hover);
	}

	char aBuf[128];
	for(int i = 0; i < Visible; i++)
	{
		const int Index = First + i;
		const float Angle = -pi / 2.0f + i * Step;
		const vec2 Pos = Center + direction(Angle) * Radius * 0.72f * Phase;
		CUIRect Label = {Pos.x - 65.0f, Pos.y - 11.0f, 130.0f, 22.0f};
		const bool Selected = Index == m_WheelSelected;
		TextRender()->TextColor(Selected ? ColorRGBA(1.0f, 0.42f, 0.46f, Phase) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f * Phase));
		Ui()->DoLabel(&Label, m_vActions[Index].m_aLabel, (Selected ? 13.0f : 10.5f) * Phase, TEXTALIGN_MC);
	}
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect CenterLabel = {Center.x - 90.0f, Center.y - 12.0f, 180.0f, 24.0f};
	if(Count == 0)
		str_copy(aBuf, TCLocalize("no quick actions"));
	else if(m_WheelSelected >= 0 && m_WheelSelected < Count)
		str_copy(aBuf, m_vActions[m_WheelSelected].m_aLabel);
	else
		str_copy(aBuf, TCLocalize("quick actions"));
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.70f * Phase);
	Ui()->DoLabel(&CenterLabel, aBuf, 9.5f * Phase, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	if(Pages > 1)
		str_format(aBuf, sizeof(aBuf), "%d / %d   ·   1-8 run   ·   Left/Right page   ·   wheel key closes", m_WheelPage + 1, Pages);
	else
		str_format(aBuf, sizeof(aBuf), "%d / %d   ·   1-8 run   ·   wheel key closes", m_WheelPage + 1, Pages);
	CUIRect Hint = {Center.x - 210.0f, Center.y + Limit * Phase + 18.0f, 420.0f, 18.0f};
	Ui()->DoLabel(&Hint, aBuf, 10.0f * Phase, TEXTALIGN_MC);

	if(m_ConfirmIndex >= 0 && time_get() < m_ConfirmUntil)
	{
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1.0f, 0.2f, 0.2f, 0.35f * Phase);
		Graphics()->DrawCircle(Center.x, Center.y, Limit * Phase, 64);
		Graphics()->QuadsEnd();
		Ui()->DoLabel(&Hint, TCLocalize("press again to confirm"), 10.0f * Phase, TEXTALIGN_MC);
	}

	RenderTools()->RenderCursor(Center + m_WheelMouse, 24.0f * Phase, Phase);
}

void CQuickActions::RenderPalette()
{
	const CUIRect Screen = *Ui()->Screen();
	CUIRect Panel = {Screen.Center().x - 230.0f, Screen.Center().y - 170.0f, 460.0f, 340.0f};
	FillRect(Panel, ColorRGBA(0.08f, 0.09f, 0.11f, 0.96f));
	CUIRect Search = {Panel.x + 10.0f, Panel.y + 10.0f, Panel.w - 20.0f, 28.0f};
	FillRect(Search, ColorRGBA(0.15f, 0.16f, 0.19f, 1.0f));
	char aBuf[MAX_LABEL + 8];
	str_format(aBuf, sizeof(aBuf), "> %s", m_aPaletteSearch);
	Ui()->DoLabel(&Search, aBuf, 13.0f, TEXTALIGN_ML);
	const std::vector<int> vFiltered = FilteredPalette();
	m_PaletteSelected = std::clamp(m_PaletteSelected, 0, std::max(0, (int)vFiltered.size() - 1));
	for(int i = 0; i < (int)vFiltered.size() && i < 10; i++)
	{
		CUIRect Row = {Panel.x + 10.0f, Panel.y + 46.0f + i * 28.0f, Panel.w - 20.0f, 26.0f};
		if(i == m_PaletteSelected)
			FillRect(Row, ColorRGBA(0.0f, 0.6f, 0.8f, 0.5f));
		Ui()->DoLabel(&Row, m_vActions[vFiltered[i]].m_aLabel, 12.0f, TEXTALIGN_ML);
	}
	if(vFiltered.empty())
	{
		CUIRect Empty = {Panel.x + 10.0f, Panel.y + 60.0f, Panel.w - 20.0f, 20.0f};
		Ui()->DoLabel(&Empty, TCLocalize("no match"), 12.0f, TEXTALIGN_ML);
	}
}

void CQuickActions::RenderHotbar()
{
	const CUIRect Screen = *Ui()->Screen();
	const int Count = std::min(10, (int)m_vActions.size());
	if(Count == 0)
		return;
	const float Width = 96.0f;
	const float Total = Width * Count;
	for(int i = 0; i < Count; i++)
	{
		CUIRect Slot = {Screen.Center().x - Total / 2.0f + i * Width, Screen.h - 76.0f, Width - 6.0f, 30.0f};
		FillRect(Slot, ColorRGBA(0.08f, 0.09f, 0.11f, 0.85f));
		char aBuf[MAX_LABEL + 8];
		str_format(aBuf, sizeof(aBuf), "%d %s", (i + 1) % 10, m_vActions[i].m_aLabel);
		Ui()->DoLabel(&Slot, aBuf, 10.0f, TEXTALIGN_MC);
	}
}

void CQuickActions::OnRender()
{
	if(!g_Config.m_FexQaEnable)
		return;
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;
	if(m_WheelActive || m_WheelAnim > 0.0f)
		RenderWheel();
	if(m_PaletteActive)
		RenderPalette();
	if(m_HotbarVisible && !m_WheelActive && !m_PaletteActive)
		RenderHotbar();
}

void CQuickActions::RemoveAction(int Index)
{
	if(Index < 0 || Index >= (int)m_vActions.size())
		return;
	m_vActions.erase(m_vActions.begin() + Index);
	m_vPending.clear();
}

bool CQuickActions::SwapActions(int A, int B)
{
	if(A < 0 || B < 0 || A >= (int)m_vActions.size() || B >= (int)m_vActions.size() || A == B)
		return false;
	std::swap(m_vActions[A], m_vActions[B]);
	m_vPending.clear();
	return true;
}
