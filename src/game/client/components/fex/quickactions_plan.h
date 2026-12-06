// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_TCLIENT_QUICKACTIONS_PLAN_H
#define GAME_CLIENT_COMPONENTS_TCLIENT_QUICKACTIONS_PLAN_H

#include <cctype>
#include <functional>
#include <map>
#include <string>
#include <vector>

/**
 * Pure planning helpers for Quick Actions. They know nothing about the client,
 * console or UI, so the offline tests can exercise exactly the path the client
 * uses before a single line is executed.
 */
namespace QuickActionsPlan
{
struct SContext
{
	const char *m_pName = "";
	const char *m_pClan = "";
	const char *m_pMap = "";
	int m_Team = -1;
	int m_NumPlayers = 0;
};

struct SStep
{
	std::string m_Line;
	std::string m_Toggle;
	bool m_Hold = false;
	int m_DelayMs = 0;
};

struct SAction
{
	int m_MinPlayers = 0;
	std::vector<SStep> m_vSteps;
};

struct SState
{
	std::map<std::string, bool> m_Toggles;
};

struct SPlannedStep
{
	std::string m_Line;
	bool m_Hold = false;
	int m_DelayMs = 0;
};

inline std::string Substitute(const std::string &Input, const SContext &Context)
{
	std::string Out;
	for(size_t i = 0; i < Input.size();)
	{
		if(Input[i] == '\\' && i + 1 < Input.size() && Input[i + 1] == '$')
		{
			Out += '$';
			i += 2;
			continue;
		}
		if(Input[i] == '$')
		{
			const std::string Rest = Input.substr(i + 1);
			auto Matches = [&](const char *pName) {
				const size_t Len = std::string(pName).size();
				if(Rest.compare(0, Len, pName) != 0)
					return false;
				return Rest.size() == Len || !std::isalpha((unsigned char)Rest[Len]);
			};
			if(Matches("name"))
			{
				Out += Context.m_pName;
				i += 5;
				continue;
			}
			if(Matches("clan"))
			{
				Out += Context.m_pClan;
				i += 5;
				continue;
			}
			if(Matches("team"))
			{
				Out += Context.m_Team == 0 ? "red" : Context.m_Team == 1 ? "blue" : Context.m_Team == 2 ? "game" : "spectators";
				i += 5;
				continue;
			}
			if(Matches("map"))
			{
				Out += Context.m_pMap;
				i += 4;
				continue;
			}
		}
		Out += Input[i++];
	}
	return Out;
}

inline std::string FirstToken(const std::string &Line)
{
	size_t Start = 0;
	while(Start < Line.size() && (Line[Start] == ' ' || Line[Start] == '\t'))
		Start++;
	size_t End = Start;
	while(End < Line.size() && Line[End] != ' ' && Line[End] != ';' && Line[End] != '\t')
		End++;
	std::string Token = Line.substr(Start, End - Start);
	for(char &c : Token)
		c = (char)std::tolower((unsigned char)c);
	return Token;
}

inline bool IsDestructive(const std::string &Line)
{
	const std::string Token = FirstToken(Line);
	return Token == "rcon" || Token == "quit" || Token == "exit" || Token == "restart" || Token == "exec";
}

/**
 * Resolves an action into the exact lines that would be executed.
 * Returns false and fills pError at the first blocking problem; steps before it
 * stay in pOut, steps after it are not planned.
 */
inline bool Plan(const SAction &Action, const SContext &Context, const SState &State,
	bool SafeMode, const std::function<bool(const std::string &)> &IsCommand,
	std::vector<SPlannedStep> &Out, std::string *pError)
{
	if(Context.m_NumPlayers < Action.m_MinPlayers)
	{
		if(pError)
			*pError = "not enough players";
		return false;
	}
	for(const SStep &Step : Action.m_vSteps)
	{
		if(!Step.m_Toggle.empty())
		{
			const auto It = State.m_Toggles.find(Step.m_Toggle);
			if(It == State.m_Toggles.end() || !It->second)
				continue;
		}
		const std::string Line = Substitute(Step.m_Line, Context);
		if(Line.empty())
			continue;
		if(SafeMode && IsDestructive(Line))
		{
			if(pError)
				*pError = "safe mode blocked destructive step: " + Line;
			return false;
		}
		const std::string Token = FirstToken(Line);
		if(IsCommand && !Token.empty() && Token[0] != '+' && Token[0] != '-' && !IsCommand(Token))
		{
			if(pError)
				*pError = "unknown command \"" + Token + "\", sequence stopped";
			return false;
		}
		SPlannedStep Planned;
		Planned.m_Line = Line;
		Planned.m_Hold = Step.m_Hold;
		Planned.m_DelayMs = Step.m_DelayMs;
		Out.push_back(Planned);
	}
	return true;
}
} // namespace QuickActionsPlan

#endif
