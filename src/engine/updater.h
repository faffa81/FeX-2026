#ifndef ENGINE_UPDATER_H
#define ENGINE_UPDATER_H

#include "kernel.h"

class IUpdater : public IInterface
{
	MACRO_INTERFACE("updater")
public:
	enum EUpdaterState
	{
		CLEAN,
		GETTING_MANIFEST,
		GOT_MANIFEST,
		PARSING_UPDATE,
		DOWNLOADING,
		MOVE_FILES,
		NEED_RESTART,
		FAIL,
	};

	virtual void Update() = 0;
	virtual void InitiateUpdate() = 0;

	/**
	 * Asks the release host (GitHub releases) for the newest release tag. Cheap, so
	 * it can run on a timer; the result is exposed through GetLatestVersion().
	 */
	virtual void CheckForUpdates() = 0;

	/**
	 * The newest released version when it differs from this build, else an empty
	 * string. The menus treat a non-empty value as "an update is available".
	 */
	virtual const char *GetLatestVersion() const = 0;

	virtual EUpdaterState GetCurrentState() = 0;
	virtual void GetCurrentFile(char *pBuf, int BufSize) = 0;
	virtual int GetCurrentPercent() = 0;
};

#endif
