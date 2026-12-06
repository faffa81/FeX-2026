// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include <gtest/gtest.h>

#include <game/client/components/tclient/quickactions_plan.h>

#include <cstdio>
#include <string>
#include <vector>

using namespace QuickActionsPlan;

namespace
{
SContext Context()
{
	SContext C;
	C.m_pName = "Bob";
	C.m_pClan = "Clan";
	C.m_pMap = "Kobra 4";
	C.m_Team = 0;
	C.m_NumPlayers = 3;
	return C;
}

SAction Action(std::vector<SStep> Steps, int MinPlayers = 0)
{
	SAction A;
	A.m_vSteps = std::move(Steps);
	A.m_MinPlayers = MinPlayers;
	return A;
}

SStep Step(const char *pLine, const char *pToggle = "", bool Hold = false, int Delay = 0)
{
	SStep S;
	S.m_Line = pLine;
	S.m_Toggle = pToggle;
	S.m_Hold = Hold;
	S.m_DelayMs = Delay;
	return S;
}

class CFakeConsole
{
	std::vector<std::string> m_vLines;

public:
	void Run(const std::vector<SPlannedStep> &Plan)
	{
		for(const SPlannedStep &Step : Plan)
			m_vLines.push_back(Step.m_Line);
	}
	const std::vector<std::string> &Lines() const { return m_vLines; }
};
} // namespace

TEST(QuickActions, KeepsOrderAndQuoting)
{
	const auto IsCommand = [](const std::string &) { return true; };
	SState State;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	const bool Ok = QuickActionsPlan::Plan(Action({Step("say \"a; b\""), Step("bind f5 \"say hi\""), Step("tc_bg_draw_color $FF0000")}), Context(), State, false, IsCommand, Plan, &Error);
	ASSERT_TRUE(Ok) << Error;
	CFakeConsole Console;
	Console.Run(Plan);
	ASSERT_EQ(Console.Lines().size(), 3u);
	EXPECT_EQ(Console.Lines()[0], "say \"a; b\"");
	EXPECT_EQ(Console.Lines()[1], "bind f5 \"say hi\"");
	EXPECT_EQ(Console.Lines()[2], "tc_bg_draw_color $FF0000");
}

TEST(QuickActions, SubstitutesAndEscapes)
{
	EXPECT_EQ(Substitute("say $name $clan $team $map", Context()), "say Bob Clan red Kobra 4");
	EXPECT_EQ(Substitute("say \\$name", Context()), "say $name");
}

TEST(QuickActions, ToggleAndConditionalStep)
{
	const auto IsCommand = [](const std::string &) { return true; };
	SState State;
	State.m_Toggles["frozen"] = false;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	ASSERT_TRUE(QuickActionsPlan::Plan(Action({Step("say always"), Step("say /unsave", "frozen")}), Context(), State, false, IsCommand, Plan, &Error));
	ASSERT_EQ(Plan.size(), 1u);
	EXPECT_EQ(Plan[0].m_Line, "say always");

	Plan.clear();
	State.m_Toggles["frozen"] = true;
	ASSERT_TRUE(QuickActionsPlan::Plan(Action({Step("say /unsave", "frozen")}), Context(), State, false, IsCommand, Plan, &Error));
	ASSERT_EQ(Plan.size(), 1u);
	EXPECT_EQ(Plan[0].m_Line, "say /unsave");
}

TEST(QuickActions, MinPlayersGuard)
{
	const auto IsCommand = [](const std::string &) { return true; };
	SState State;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	SContext Few = Context();
	Few.m_NumPlayers = 1;
	EXPECT_FALSE(QuickActionsPlan::Plan(Action({Step("say gg")}, 2), Few, State, false, IsCommand, Plan, &Error));
	EXPECT_TRUE(Plan.empty());
	EXPECT_EQ(Error, "not enough players");
}

TEST(QuickActions, SafeModeStopsAtDestructiveStep)
{
	const auto IsCommand = [](const std::string &) { return true; };
	SState State;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	EXPECT_FALSE(QuickActionsPlan::Plan(Action({Step("say before"), Step("rcon kick 1"), Step("say after")}), Context(), State, true, IsCommand, Plan, &Error));
	ASSERT_EQ(Plan.size(), 1u);
	EXPECT_EQ(Plan[0].m_Line, "say before");
	EXPECT_NE(Error.find("safe mode"), std::string::npos);
}

TEST(QuickActions, StopsAtUnknownCommand)
{
	const auto IsCommand = [](const std::string &Token) { return Token == "say"; };
	SState State;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	EXPECT_FALSE(QuickActionsPlan::Plan(Action({Step("say one"), Step("nope two"), Step("say three")}), Context(), State, false, IsCommand, Plan, &Error));
	ASSERT_EQ(Plan.size(), 1u);
	EXPECT_EQ(Plan[0].m_Line, "say one");
	EXPECT_EQ(Error, "unknown command \"nope\", sequence stopped");
}

TEST(QuickActions, BindwheelImportParity)
{
	const auto IsCommand = [](const std::string &) { return true; };
	const std::string BindwheelLine = "say gg";
	const std::string ImportedLine = Substitute(Step("say gg").m_Line, Context());
	SState State;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	ASSERT_TRUE(QuickActionsPlan::Plan(Action({Step(ImportedLine.c_str())}), Context(), State, false, IsCommand, Plan, &Error));
	ASSERT_EQ(Plan.size(), 1u);
	EXPECT_EQ(Plan[0].m_Line, BindwheelLine);
}

TEST(QuickActions, SimulateOutput)
{
	const auto IsCommand = [](const std::string &) { return true; };
	SState State;
	State.m_Toggles["frozen"] = true;
	std::vector<SPlannedStep> Plan;
	std::string Error;
	ASSERT_TRUE(QuickActionsPlan::Plan(Action({Step("say gg"), Step("say /unsave", "frozen"), Step("+bg_draw", "", true, 50), Step("tc_bg_draw_color $FF0000")}), Context(), State, false, IsCommand, Plan, &Error));
	for(const SPlannedStep &Step : Plan)
		printf("%s\n", Step.m_Line.c_str());
	ASSERT_EQ(Plan.size(), 4u);
}
