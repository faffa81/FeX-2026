// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_FEX_PASSWORDS_H
#define GAME_CLIENT_COMPONENTS_FEX_PASSWORDS_H

#include <engine/console.h>

#include <game/client/component.h>

#include <string>
#include <vector>

class IConfigManager;

/**
 * Stores per-server register/login credentials and sends the chat commands some
 * servers expect: /register <name> <password>, /login <name> <password> and
 * /login <password>.
 */
class CPasswords : public CComponent
{
public:
	enum
	{
		MAX_ENTRIES = 64,
		MAX_LABEL = 64,
		MAX_NAME = 64,
		MAX_PASSWORD = 128,
	};

	struct SEntry
	{
		char m_aLabel[MAX_LABEL] = "";
		char m_aName[MAX_NAME] = "";
		char m_aPassword[MAX_PASSWORD] = "";
	};

private:
	std::vector<SEntry> m_vEntries;

	static void ConAdd(IConsole::IResult *pResult, void *pUserData);
	static void ConRemove(IConsole::IResult *pResult, void *pUserData);
	static void ConList(IConsole::IResult *pResult, void *pUserData);
	static void ConGenerate(IConsole::IResult *pResult, void *pUserData);
	static void ConRegister(IConsole::IResult *pResult, void *pUserData);
	static void ConLogin(IConsole::IResult *pResult, void *pUserData);
	static void ConLoginOnly(IConsole::IResult *pResult, void *pUserData);

	static void ConfigSaveCallback(IConfigManager *pConfigManager, void *pUserData);

	int Find(const char *pLabel) const;

public:
	CPasswords();
	int Sizeof() const override { return sizeof(*this); }
	void OnConsoleInit() override;

	const std::vector<SEntry> &Entries() const { return m_vEntries; }
	bool Add(const char *pLabel, const char *pName, const char *pPassword);
	/** Rewrites an existing entry. False for an empty field or a duplicate label. */
	bool Update(int Index, const char *pLabel, const char *pName, const char *pPassword);
	void Remove(int Index);
	/** Sends the chat command for an entry. Returns false when it could not be sent. */
	bool Send(int Index, int Mode);

	/** 0 = /register name password, 1 = /login name password, 2 = /login password */
	enum
	{
		MODE_REGISTER = 0,
		MODE_LOGIN = 1,
		MODE_LOGIN_ONLY = 2,
	};

	static void SuggestPassword(char *pOut, int OutSize);
};

#endif
