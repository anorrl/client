/* Copyright 2003-2006 ROBLOX Corporation, All Rights Reserved */


// third time's the charm
#include "network/api.h"
#include "Client.h"
#include "Server.h"
#include "ServerReplicator.h"
#include "ClientReplicator.h"
#include "Players.h"
#include "Player.h"
#include "Marker.h"

#include "NetworkSettings.h"
#include "v8datamodel/DataModel.h"
#include "v8datamodel/GlobalSettings.h"
#include "v8datamodel/HackDefines.h"
#include "v8datamodel/Workspace.h"
#include "GuidRegistryService.h"
#include "RakNetVersion.h"
#include "util/Utilities.h"
#include "FastLog.h"

// RakNet
#include "StringCompressor.h"
#include "StringTable.h"

#include "VMProtectSDK.h"

#include <boost/algorithm/string.hpp>

FASTSTRINGVARIABLE(ClientExternalBrowserUserAgent, "ANORRL/WinInet")

#define ANORRL_URL_IDENTIFIER "anorrl.com/"

#pragma comment (lib, "Ws2_32.lib")

std::string ARL::Network::versionB;
std::string ARL::Network::securityKey;
unsigned int ARL::initialProgramHash = 0;

#if RAKNET_PROTOCOL_VERSION!=5
#error
#endif


ARL_REGISTER_CLASS(ARL::Network::Client);
ARL_REGISTER_CLASS(ARL::Network::Server);
ARL_REGISTER_CLASS(ARL::Network::Player);
ARL_REGISTER_CLASS(ARL::Network::Players);
ARL_REGISTER_CLASS(ARL::NetworkSettings);
ARL_REGISTER_CLASS(ARL::Network::Peer);
ARL_REGISTER_CLASS(ARL::Network::Marker);
ARL_REGISTER_CLASS(ARL::Network::Replicator);
ARL_REGISTER_CLASS(ARL::Network::ServerReplicator);
ARL_REGISTER_CLASS(ARL::Network::ClientReplicator);
ARL_REGISTER_CLASS(ARL::Network::GuidRegistryService);

ARL_REGISTER_ENUM(PacketPriority);
ARL_REGISTER_ENUM(PacketReliability);
ARL_REGISTER_ENUM(ARL::Network::FilterResult);
ARL_REGISTER_ENUM(ARL::Network::Player::MembershipType);
ARL_REGISTER_ENUM(ARL::Network::Player::ChatMode);
ARL_REGISTER_ENUM(ARL::Network::Players::PlayerChatType);
ARL_REGISTER_ENUM(ARL::Network::Players::ChatOption);
ARL_REGISTER_ENUM(ARL::NetworkSettings::PhysicsSendMethod);
ARL_REGISTER_ENUM(ARL::NetworkSettings::PhysicsReceiveMethod);

namespace ARL {
	namespace Network {
		// Prevent string compressors from being created at the same time
		class SafeInitFree
		{
		public:
			SafeInitFree()
			{
				RakNet::StringCompressor::AddReference();
				RakNet::StringTable::AddReference();
			}
			~SafeInitFree()
			{
				RakNet::StringCompressor::RemoveReference();
				RakNet::StringTable::RemoveReference();
			}
		};
	}
}

static bool _isPlayerAuthenticationEnabled;

bool ARL::Network::isPlayerAuthenticationEnabled()
{
	return _isPlayerAuthenticationEnabled;
}

bool ARL::Network::isNetworkClient(const Instance* context)
{
	return ServiceProvider::find<Client>(context) != NULL;
}

#if defined(ARL_ACC_SECURITY)
static shared_ptr<ARL::Network::ServerReplicator> createSecureReplicator(RakNet::SystemAddress a, ARL::Network::Server* s, ARL::NetworkSettings* networkSettings)
{
	return ARL::Creatable<ARL::Instance>::create<ARL::Network::CheatHandlingServerReplicator>(a, s, networkSettings);
}
#endif

static void initVersion1()
{
	// security key: generated externally (version+platform+product+salt), modify per release, send from client to server
	//22.02.2026pcplayeralrrololrl, sha1: 1b37be449664bfe8d75d5fe4022e20e40b9b1984, then rot13 and put below
	ARL::Network::securityKey = ARL::rot13("1o37or449664osr8q75q5sr4022r20r40o9o1984");

	ARL::Network::versionB += '7';
	ARL::Network::versionB += (char)79;
}

static void initVersion2()
{
	// TODO: Obfuscate even more?
	ARL::Network::versionB += "l";
	ARL::Network::versionB += 'E';
}



void ARL::Network::initWithServerSecurity()
{
	initVersion1();
	initWithoutSecurity();
#if defined(ARL_ACC_SECURITY)
	_isPlayerAuthenticationEnabled = true;
	Server::createReplicator = createSecureReplicator;
#endif
	initVersion2();
}


void ARL::Network::initWithPlayerSecurity()
{
	initVersion1();
	initWithoutSecurity();
	initVersion2();
}

void ARL::Network::initWithCloudEditSecurity()
{
	// Keep this in sync with initWithoutSecurity password
	versionB = "";
	versionB += "^";
	versionB += (char)17;
}

void ARL::Network::initWithoutSecurity()
{
	VMProtectBeginMutation("22");
	_isPlayerAuthenticationEnabled = false;

	static SafeInitFree safeInitFree;

	// Forces registration of Descriptors
	Client::classDescriptor();
	Server::classDescriptor();
	versionB += "^";
	Player::classDescriptor();
	Players::classDescriptor();
	GlobalAdvancedSettings::classDescriptor();
	NetworkSettings::classDescriptor();
	versionB += (char)17;

	// Force instantiation of NetworkSettings singleton
	NetworkSettings::singleton();
	VMProtectEnd();
}

void ARL::Network::setVersion(const char* version)
{
	if (version)
		versionB = version;
}

void ARL::Network::setSecurityVersions(const std::vector<std::string>& versions)
{
	Server::setAllowedSecurityVersions(versions);
}

bool ARL::Network::isTrustedContent(const char* url)
{
	if(!ARL::ContentProvider::isUrl(url))
		return false;

	std::string urlString(url);
	boost::algorithm::to_lower(urlString);

	size_t foundPos = urlString.find(ANORRL_URL_IDENTIFIER);
urlString = urlString.substr(foundPos,std::string::npos); // remove all of string before URL_IDENTIFIER
    
    // put our iterator at end of URL_IDENTIFIER
    foundPos = sizeof(ANORRL_URL_IDENTIFIER) - 1;

	while(foundPos < urlString.size() && (urlString[foundPos] == '\\' || urlString[foundPos] == '/'))
		++foundPos;

	if(foundPos >= urlString.size())
		return false;

	return	urlString.substr(foundPos,5)	== "asset"			|| 
		urlString.substr(foundPos,4)		== "game"			|| 
		urlString.substr(foundPos,9)		== "analytics"		||
		urlString.substr(foundPos,3)		== "ide"			|| 
		urlString.substr(foundPos,6)		== "images"			||
		urlString.substr(foundPos,6)		== "thumbs"			||
		urlString.substr(foundPos,2)		== "ui"				||
		urlString.substr(foundPos,11)		== "persistence"	||
		urlString.substr(foundPos,8)		== "rolesets"		||
		urlString.substr(foundPos,4)		== "auth"			||
		urlString.substr(foundPos,8)		== "currency"		||
		urlString.substr(foundPos,11)		== "marketplace"	||
		urlString.substr(foundPos,9)		== "ownership"		||
		urlString.substr(foundPos,13)		== "placerolesets";
}

#if !defined(ARL_STUDIO_BUILD)
namespace {
#if defined(_WIN32)

void isDebuggedDirectThreadFunc(weak_ptr<ARL::DataModel> weakDataModel) {
#if !defined(LOVE_ALL_ACCESS) && !defined(_NOOPT) && !defined(_DEBUG)
	VMProtectBeginMutation("23");
	static const int kSleepBetweenChecksMillis = 1500;

	while (true) {
		shared_ptr<ARL::DataModel> dataModel = weakDataModel.lock();
		if (!dataModel) { break; }

		unsigned int mask = static_cast<unsigned int>(
			VMProtectIsDebuggerPresent(true /*check for kernel debuggers too*/)) *
			HATE_DEBUGGER;
		dataModel->addHackFlag(mask);

		boost::this_thread::sleep(boost::posix_time::milliseconds(kSleepBetweenChecksMillis));
	}
	VMProtectEnd();
#endif
}

#else
bool isDebuggerPresent()
{
#if defined(__APPLE__)
    // macOS/iOS
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid()};
    struct kinfo_proc info = {};
    size_t size = sizeof(info);

    if (sysctl(mib, sizeof(mib) / sizeof(*mib), &info, &size, NULL, 0) == 0)
        return (info.kp_proc.p_flag & P_TRACED) != 0;

    return false;
#elif defined(__linux__)
    // Linux - check /proc/self/status for TracerPid
    std::ifstream statusFile("/proc/self/status");
    std::string line;

    while (std::getline(statusFile, line))
    {
        if (line.compare(0, 10, "TracerPid:") == 0)
        {
            int tracerPid = std::stoi(line.substr(10));
            return tracerPid != 0;
        }
    }
    return false;
#elif defined(__unix__) || defined(__posix__)
    // Generic Unix fallback using ptrace
    if (ptrace(PTRACE_TRACEME, 0, 1, 0) < 0)
        return true; // Already being traced

    ptrace(PTRACE_DETACH, 0, 1, 0);
    return false;
#else
    return false; // Unknown platform
#endif
}


void isDebuggedDirectThreadFunc(weak_ptr<ARL::DataModel> weakDataModel)
{
    static const int kSleepBetweenChecksMillis = 1500;

    while (true)
    {
        shared_ptr<ARL::DataModel> dataModel = weakDataModel.lock();
        if (!dataModel)
        {
            break;
        }

        unsigned int mask = static_cast<unsigned int>(isDebuggerPresent()) * HATE_DEBUGGER;
        dataModel->addHackFlag(mask);

        boost::this_thread::sleep(boost::posix_time::milliseconds(kSleepBetweenChecksMillis));
    }
}

#endif
} // namespace

void ARL::spawnDebugCheckThreads(weak_ptr<ARL::DataModel> dataModel) {
	boost::thread t(boost::bind(&isDebuggedDirectThreadFunc, dataModel));
}

#endif
