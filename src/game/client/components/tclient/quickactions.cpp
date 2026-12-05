#include "quickactions.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/shared/config.h>

#include <game/client/gameclient.h>

#include <algorithm>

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
	pThis->m_BuildAction.m_CooldownMs = g_Config.m_TcQaCooldownMs;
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
	Action.m_CooldownMs = g_Config.m_TcQaCooldownMs;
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
		if(Pending.m_Action < 0 || Pending.m_Action >= (int)m_vActions.size())
			continue;
		const SAction &Action = m_vActions[Pending.m_Action];
		if(Pending.m_Step < 0 || Pending.m_Step >= (int)Action.m_vSteps.size())
			continue;
		ExecuteStep(Pending.m_Action, Action.m_vSteps[Pending.m_Step], false, nullptr);
	}
}

void CQuickActions::OnReset()
{
	m_vPending.clear();
	m_vHeld.clear();
	m_Building = false;
}

void CQuickActions::OnRelease()
{
	ReleaseHeld();
}

void CQuickActions::Substitute(const char *pIn, char *pOut, int OutSize)
{
	char *pDst = pOut;
	const char *pEnd = pOut + OutSize - 1;
	int LocalId = GameClient()->m_Snap.m_LocalClientId;
	for(const char *pSrc = pIn; *pSrc && pDst < pEnd;)
	{
		if(*pSrc == '\\' && pSrc[1] == '$')
		{
			*pDst++ = '$';
			pSrc += 2;
			continue;
		}
		if(*pSrc == '$')
		{
			const char *pName = pSrc + 1;
			const char *pValue = nullptr;
			int Len = 0;
			if(str_startswith_nocase(pName, "name") != nullptr && (pName[4] == '\0' || !isalpha((unsigned char)pName[4])))
			{
				pValue = LocalId >= 0 ? GameClient()->m_aClients[LocalId].m_aName : g_Config.m_PlayerName;
				Len = 4;
			}
			else if(str_startswith_nocase(pName, "clan") != nullptr && (pName[4] == '\0' || !isalpha((unsigned char)pName[4])))
			{
				pValue = LocalId >= 0 ? GameClient()->m_aClients[LocalId].m_aClan : g_Config.m_PlayerClan;
				Len = 4;
			}
			else if(str_startswith_nocase(pName, "team") != nullptr && (pName[4] == '\0' || !isalpha((unsigned char)pName[4])))
			{
				const int Team = GameClient()->m_Snap.m_pLocalInfo ? GameClient()->m_Snap.m_pLocalInfo->m_Team : -1;
				pValue = Team == 0 ? "red" : Team == 1 ? "blue" : Team == 2 ? "game" : "spectators";
				Len = 4;
			}
			else if(str_startswith_nocase(pName, "map") != nullptr && (pName[3] == '\0' || !isalpha((unsigned char)pName[3])))
			{
				pValue = GameClient()->Map()->BaseName();
				Len = 3;
			}
			if(pValue)
			{
				while(*pValue && pDst < pEnd)
					*pDst++ = *pValue++;
				pSrc += 1 + Len;
				continue;
			}
		}
		*pDst++ = *pSrc++;
	}
	*pDst = '\0';
}

bool CQuickActions::IsDestructive(const char *pLine) const
{
	char aToken[64] = "";
	int i = 0;
	while(*pLine == ' ' || *pLine == '\t')
		pLine++;
	while(*pLine && *pLine != ' ' && *pLine != ';' && i < (int)sizeof(aToken) - 1)
		aToken[i++] = tolower((unsigned char)*pLine++);
	aToken[i] = '\0';
	return str_comp(aToken, "rcon") == 0 || str_comp(aToken, "quit") == 0 ||
	       str_comp(aToken, "exit") == 0 || str_comp(aToken, "restart") == 0 ||
	       str_comp(aToken, "exec") == 0;
}

bool CQuickActions::CanRun(const SAction &Action) const
{
	if(!g_Config.m_TcQaEnable)
		return false;
	const int64_t Cooldown = (int64_t)(Action.m_CooldownMs > 0 ? Action.m_CooldownMs : g_Config.m_TcQaCooldownMs) * time_freq() / 1000;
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
		if((Action.m_When & WHEN_SPEC_TEAM) && Team != -1)
			return false;
		if((Action.m_When & WHEN_SPECTATE) && Team != -1)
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
	if(!Simulate && g_Config.m_TcQaConfirm && Action.m_Confirm)
	{
		// The UI performs the double-press confirmation; the console path refuses.
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "action requires confirmation");
		return false;
	}

	if(Action.m_aToggle[0])
	{
		const int ToggleIndex = FindToggle(Action.m_aToggle);
		if(ToggleIndex >= 0)
			m_vToggles[ToggleIndex].m_On = !m_vToggles[ToggleIndex].m_On;
	}

	Action.m_LastRun = Simulate ? Action.m_LastRun : time_get();
	int64_t Due = 0;
	const int64_t Now = time_get();
	for(int i = 0; i < (int)Action.m_vSteps.size(); i++)
	{
		const SStep &Step = Action.m_vSteps[i];
		Due += Step.m_DelayMs;
		if(Simulate || Due == 0)
		{
			if(!ExecuteStep(Index, Step, Simulate, pOut))
			{
				// Drop not-yet-run steps of this action, including scheduled ones.
				for(size_t j = 0; j < m_vPending.size();)
				{
					if(m_vPending[j].m_Action == Index)
						m_vPending.erase(m_vPending.begin() + j);
					else
						j++;
				}
				return false;
			}
			continue;
		}
		SPending Pending;
		Pending.m_Action = Index;
		Pending.m_Step = i;
		Pending.m_Due = Now + Due * time_freq() / 1000;
		m_vPending.push_back(Pending);
	}
	return true;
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

bool CQuickActions::ExecuteStep(int ActionIndex, const SStep &Step, bool Simulate, std::string *pOut)
{
	if(Step.m_aToggle[0])
	{
		const int ToggleIndex = FindToggle(Step.m_aToggle);
		if(ToggleIndex < 0 || !m_vToggles[ToggleIndex].m_On)
			return true;
	}

	char aLine[MAX_STEP];
	Substitute(Step.m_aLine, aLine, sizeof(aLine));
	if(aLine[0] == '\0')
	{
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", "step resolved to an empty line, skipped");
		return true;
	}
	if(IsDestructive(aLine) && g_Config.m_TcQaSafeMode)
	{
		char aBuf[MAX_STEP + 64];
		str_format(aBuf, sizeof(aBuf), "safe mode blocked destructive step: %s", aLine);
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
		return false;
	}

	if(Simulate)
	{
		if(pOut)
		{
			*pOut += aLine;
			*pOut += '\n';
		}
		return true;
	}

	// Stop at the first step whose command does not exist locally.
	char aToken[64] = "";
	int i = 0;
	const char *p = aLine;
	while(*p == ' ')
		p++;
	while(*p && *p != ' ' && *p != ';' && i < (int)sizeof(aToken) - 1)
		aToken[i++] = *p++;
	aToken[i] = '\0';
	if(aToken[0] != '+' && aToken[0] != '-' && Console()->GetCommandInfo(aToken, -1, false) == nullptr)
	{
		char aBuf[MAX_STEP + 64];
		str_format(aBuf, sizeof(aBuf), "unknown command \"%s\", sequence stopped", aToken);
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aBuf);
		return false;
	}

	if(g_Config.m_TcQaFeedback != 0 && m_vActions[ActionIndex].m_Feedback != 0)
		Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "quickactions", aLine);

	if(Step.m_Hold && aToken[0] == '+')
		m_vHeld.emplace_back(aLine);
	Console()->ExecuteLine(aLine, IConsole::CLIENT_ID_UNSPECIFIED);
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
		Action.m_CooldownMs = g_Config.m_TcQaCooldownMs;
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
	if(g_Config.m_TcQaStatePersist)
	{
		for(const SToggle &Toggle : pThis->m_vToggles)
		{
			str_format(aBuf, sizeof(aBuf), "quickaction_state %s %d", Toggle.m_aName, Toggle.m_On ? 1 : 0);
			pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
		}
	}
}
