// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_FEX_PASSWORDS_H
#define GAME_CLIENT_COMPONENTS_FEX_PASSWORDS_H

#include <engine/console.h>

#include <game/client/component.h>

#include <string>
#include <vector>

/**
 * Stores per-server register/login credentials and sends the chat commands some
 * servers expect: /register <name> <password>, /login <name> <password> and
 * /login <password>.
 *
 * Entries live in an encrypted vault next to the client config, not in the
 * plain-text settings file. An entry with an empty label is bound to the server
 * it was saved on and is used to log in automatically when that server is
 * joined again.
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
		MAX_SERVER = 128,
	};

	struct SEntry
	{
		char m_aLabel[MAX_LABEL] = "";
		char m_aName[MAX_NAME] = "";
		char m_aPassword[MAX_PASSWORD] = "";
		/** Host and port the entry is bound to, empty for labelled entries. */
		char m_aServer[MAX_SERVER] = "";
	};

private:
	std::vector<SEntry> m_vEntries;
	unsigned char m_aVaultKey[32] = {};
	bool m_VaultKeyLoaded = false;
	bool m_VaultLoaded = false;

	int m_AutoLoginIndex = -1;
	int64_t m_AutoLoginAt = 0;
	int64_t m_AutoLoginDeadline = 0;

	static void ConAdd(IConsole::IResult *pResult, void *pUserData);
	static void ConRemove(IConsole::IResult *pResult, void *pUserData);
	static void ConList(IConsole::IResult *pResult, void *pUserData);
	static void ConGenerate(IConsole::IResult *pResult, void *pUserData);
	static void ConRegister(IConsole::IResult *pResult, void *pUserData);
	static void ConLogin(IConsole::IResult *pResult, void *pUserData);
	static void ConLoginOnly(IConsole::IResult *pResult, void *pUserData);

	void LoadKey();
	void LoadVault();
	bool SaveVault() const;

	int Find(const char *pLabel) const;

public:
	CPasswords();
	int Sizeof() const override { return sizeof(*this); }
	void OnInit() override;
	void OnConsoleInit() override;
	void OnUpdate() override;
	void OnStateChange(int NewState, int OldState) override;

	const std::vector<SEntry> &Entries() const { return m_vEntries; }
	/**
	 * Stores an entry. An empty label binds the entry to pServer, or to the
	 * server currently joined when pServer is null. Returns false for an empty
	 * name or password, a duplicate label, a duplicate auto-login server or a
	 * full list.
	 */
	bool Add(const char *pLabel, const char *pName, const char *pPassword, const char *pServer = nullptr);
	/** Rewrites an existing entry. Same rules as Add. */
	bool Update(int Index, const char *pLabel, const char *pName, const char *pPassword, const char *pServer = nullptr);
	void Remove(int Index);
	/** Sends the chat command for an entry. Returns false when it could not be sent. */
	bool Send(int Index, int Mode);
	/** True for an entry that logs in by itself when its server is joined. */
	bool IsAutoLogin(int Index) const { return Index >= 0 && Index < (int)m_vEntries.size() && m_vEntries[Index].m_aLabel[0] == '\0'; }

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
