#include "stdafx.h"

#include "util/DiscordHandler.h"

DYNAMIC_FASTFLAGVARIABLE(EnableDiscordRPC, false)

namespace ARL {

	bool DiscordHandler::initialized = false;
	std::string DiscordHandler::state = std::string("[[ state here ]]");
	std::string DiscordHandler::details = std::string("[[ details here ]]");

	void DiscordHandler::SetDetails(std::string value) {
		if (!initialized || !DFFlag::EnableDiscordRPC)
			return;

		details = value;

		UpdateActivity();
	}

	void DiscordHandler::SetState(std::string value) {
		if (!initialized || !DFFlag::EnableDiscordRPC)
			return;

		state = value;

		UpdateActivity();
	}

	void DiscordHandler::Initialise(const char* applicationID)
	{
		if (initialized || !DFFlag::EnableDiscordRPC)
			return;

#if !defined(ARL_ACC_SECURITY) && !defined(__linux__)
		DiscordEventHandlers handlers;
		memset(&handlers, 0, sizeof(handlers));
		
		Discord_Initialize(applicationID, &handlers, 0, NULL);
#endif
		// This is really unsafe but works anyway
		initialized = true;
		UpdateActivity();
	}

	void DiscordHandler::UpdateActivity()
	{
		if (!initialized || !DFFlag::EnableDiscordRPC)
			return;

#if !defined(ARL_ACC_SECURITY) && !defined(__linux__)
		DiscordRichPresence discordPresence;
		memset(&discordPresence, 0, sizeof(discordPresence));
		discordPresence.state = state.c_str();
		discordPresence.details = details.c_str();
		discordPresence.startTimestamp = std::time(0);
		discordPresence.instance = 1;
		Discord_UpdatePresence(&discordPresence);
#endif
	}

	void DiscordHandler::Shutdown()
	{
		if (!initialized || !DFFlag::EnableDiscordRPC)
			return;
#if !defined(ARL_ACC_SECURITY) && !defined(__linux__)
		Discord_ClearPresence();
		Discord_Shutdown();
#endif
		initialized = false;
	}
}
