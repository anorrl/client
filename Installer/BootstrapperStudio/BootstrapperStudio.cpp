// BootstrapperStudio.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "BootstrapperStudio.h"
#include "ProcessInformation.h"
#include "SettingsLoader.h"
#include "Bootstrapper.h"
#include "HttpTools.h"
#include "StudioProgressDialog.h"
#include "VersionInfo.h"

// TODO - rename to just "ANORRL Studio"
static const TCHAR* BootstrapperStudioFileName    = _T(STUDIOBOOTSTAPPERNAMEBETA);
static const TCHAR* ANORRLStudioAppFileName         = _T(STUDIOEXENAME);
static const TCHAR* BootstrapperMutexName           = _T("www.anorrl.com/bootstrapperStudio");
static const TCHAR* StartANORRLStudioAppMutex       = _T("www.anorrl.com/startANORRLStudioApp");
static const TCHAR* FriendlyName                    = _T("ANORRL Studio");
static const TCHAR* StartEvent                      = _T("www.anorrl.com/anorrlStudioStartedEvent");

static Bootstrapper* newBootstrapper(HINSTANCE hInstance)
{
	return new BootstrapperStudio(hInstance);
}

int APIENTRY _tWinMain(HINSTANCE hInstance,
					   HINSTANCE hPrevInstance,
					   LPTSTR    lpCmdLine,
					   int       nCmdShow)
{
	if(0 == lstrcmp(lpCmdLine, _T("--version")))
	{
		CVersionInfo vi;
		vi.Load(_AtlBaseModule.m_hInst);
		std::string versionNumber = vi.GetFileVersionAsDotString();
		MessageBoxA(NULL, versionNumber.c_str(), "Version", MB_OK);
		return 0;
	}
	UNREFERENCED_PARAMETER(hPrevInstance);
	return BootstrapperMain(hInstance,nCmdShow,&newBootstrapper);
}

BootstrapperStudio::BootstrapperStudio(HINSTANCE hInstance)
	:Bootstrapper(hInstance)
{
    LOG_ENTRY("BootstrapperStudio::BootstrapperStudio1");

	_versionFileName = _T("ANORRLStudioVersion.txt");
	_versionGuidName = _T(VERSIONGUIDNAMESTUDIO);

	_protocolHandlerScheme = getStudioProtocolScheme(BaseHost());
}

std::wstring BootstrapperStudio::GetRegistryPath() const
{
	return getStudioRegistryPath();
}

std::wstring BootstrapperStudio::GetRegistrySubPath() const
{
	return getStudioRegistrySubPath();
}

const wchar_t *BootstrapperStudio::GetVersionFileName() const
{
	return _versionFileName.c_str();
}

const wchar_t *BootstrapperStudio::GetGuidName() const
{
	return _versionGuidName.c_str();
}

const wchar_t *BootstrapperStudio::GetStartAppMutexName() const
{
	return StartANORRLStudioAppMutex;
}

const wchar_t *BootstrapperStudio::GetBootstrapperMutexName() const
{
	return BootstrapperMutexName;
}

std::wstring BootstrapperStudio::GetBootstrapperFileName() const
{
	return std::wstring(BootstrapperStudioFileName);
}

std::wstring BootstrapperStudio::GetANORRLAppFileName() const 
{ 
	return std::wstring(ANORRLStudioAppFileName);
}

const wchar_t* BootstrapperStudio::GetFriendlyName() const
{
    return FriendlyName;
}

std::wstring BootstrapperStudio::GetProductCodeKey() const
{
	return getStudioInstallKey();
}

const wchar_t* BootstrapperStudio::GetProtocolHandlerUrlScheme() const
{
	return _protocolHandlerScheme.c_str();
}

void BootstrapperStudio::LoadSettings()
{
	try
	{
		SettingsLoader loader(BaseHost());
		settings.ReadFromStream(loader.GetSettingsString("WindowsStudioBootstrapperSettings").c_str());

		HttpTools::httpBoostPostTimeout = settings.GetValueHttpBoostPostTimeout();
	}
	catch (std::exception e)
	{
	}
}

void BootstrapperStudio::RegisterEvent(const TCHAR *eventName)
{
	std::wstring event = format_string(_T("Studio%s"), eventName);
	LOG_ENTRY1("BootstrapperStudio::RegisterEvent event=%S", event.c_str());
	counters->registerEvent(event.c_str(), settings.GetValueCountersFireImmediately());
}

void BootstrapperStudio::FlushEvents()
{
	int load = settings.GetValueCountersLoad();
	if (load > 100) // this should not be the case ever
	{
		load = 100;
	}

	if (load > 0) 
	{
		if ((rand() % 100/load) == 0)
		{
			counters->reportEvents();
		}
	}
}

bool BootstrapperStudio::PerModeLoggingEnabled() {
	return settings.GetValuePerModeLoggingEnabled();
}

void BootstrapperStudio::initialize()
{
	LOG_ENTRY("BootstrapperStudio::initialize");
	counters.reset(new CountersClient(BaseHost(), "76E5A40C-3AE1-4028-9F10-7C62520BD94F", &logger));

	Bootstrapper::initialize();
}

void BootstrapperStudio::createDialog()
{
	dialog.reset(new CStudioProgressDialog(hInstance, this));
	dialog->InitDialog();
}

void BootstrapperStudio::StartANORRLApp(bool fromInstall)
{
	LOG_ENTRY("BootstrapperStudio::StartANORRLApp");

	if (settings.GetValueShowInstallSuccessPrompt() && fromInstall)
	{
		dialog->ShowSuccessPrompt();
		return;
	}

    CEvent startEvent(NULL, TRUE, FALSE, StartEvent);
	startEvent.Reset();

    CEvent readyEvent;
	if ( !editArgs.readyEvent.empty() )
	{
		LOG_ENTRY1("BootstrapperStudio::StartANORRLApp - Play game, syncGameEventName = %s", editArgs.readyEvent.c_str());
		readyEvent.Open(EVENT_MODIFY_STATE, FALSE, convert_s2w(editArgs.readyEvent).c_str());
	}

    anorrlAppArgs += _T(" ") + convert_s2w(SharedLauncher::StartEventArgument) + _T(" ") + StartEvent;
    anorrlAppArgs += _T(" ") + SharedLauncher::generateEditCommandLine(editArgs);
 
	CProcessInformation pi;
	CreateProcess((programDirectory() + GetANORRLAppFileName()).c_str(), anorrlAppArgs.c_str(), pi);

	LOG_ENTRY1("BootstrapperStudio::StartANORRLApp - waiting for %S",StartEvent);
	influxDb.addPoint("WaitingForAppStart", GetElapsedTime() / 1000.0f);
	::WaitForSingleObject(startEvent,10 * 1000);
	influxDb.addPoint("WaitingForAppEnd", GetElapsedTime() / 1000.0f);

    if ( !editArgs.readyEvent.empty() )
	{
		LOG_ENTRY("BootstrapperStudio::StartANORRLApp - Setting ready event");
		readyEvent.Set();
	}
}

void BootstrapperStudio::DeployComponents(bool isUpdating, bool commitData)
{
	std::vector<std::pair<std::wstring, std::wstring> > files;
	createDirectory((programDirectory() + _T("content")).c_str());
	createDirectory((programDirectory() + _T("content\\avatar")).c_str());
	createDirectory((programDirectory() + _T("content\\configs")).c_str());
	createDirectory((programDirectory() + _T("content\\fonts")).c_str());
	createDirectory((programDirectory() + _T("content\\particles")).c_str());
	createDirectory((programDirectory() + _T("content\\retros")).c_str());
	createDirectory((programDirectory() + _T("content\\sky")).c_str());
	createDirectory((programDirectory() + _T("content\\sounds")).c_str());
	createDirectory((programDirectory() + _T("content\\textures")).c_str());
	
	createDirectory((programDirectory() + _T("PlatformContent")).c_str());
	createDirectory((programDirectory() + _T("PlatformContent\\pc")).c_str());
	createDirectory((programDirectory() + _T("PlatformContent\\pc\\textures")).c_str());
	createDirectory((programDirectory() + _T("PlatformContent\\pc\\terrain")).c_str());
	
	createDirectory((programDirectory() + _T("shaders")).c_str());

	createDirectory((programDirectory() + _T("content\\scripts")).c_str());
	createDirectory((programDirectory() + _T("BuiltInPlugins")).c_str());
	createDirectory((programDirectory() + _T("imageformats")).c_str());

	//files.push_back(std::pair<std::wstring, std::wstring>(_T("redist.zip"), _T("")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("ANORRLStudio.zip"), _T("")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("Libraries.zip"), _T("")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-avatar.zip"), _T("content\\avatar\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-configs.zip"), _T("content\\configs\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-fonts.zip"), _T("content\\fonts\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-particles.zip"), _T("content\\particles\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-retros.zip"), _T("content\\retros\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-sky.zip"), _T("content\\sky\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-sounds.zip"), _T("content\\sounds\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-textures.zip"), _T("content\\textures\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("platformcontent-textures.zip"), _T("PlatformContent\\pc\\textures\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("platformcontent-terrain.zip"), _T("PlatformContent\\pc\\terrain\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("shaders.zip"), _T("shaders\\")));

	files.push_back(std::pair<std::wstring, std::wstring>(_T("content-scripts.zip"), _T("content\\scripts\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("BuiltInPlugins.zip"), _T("BuiltInPlugins\\")));
	files.push_back(std::pair<std::wstring, std::wstring>(_T("imageformats.zip"), _T("imageformats\\")));

	DoDeployComponents(files, isUpdating, commitData);
}

void BootstrapperStudio::registerFileTypes()
{
    // register file extensions
	{
        // arl
		CRegKey arl = CreateKey(classesKey, _T(".arl"), _T("ANORRL.Place"));
		CRegKey anorrl_place = CreateKey(arl, _T("ANORRL.Place"), NULL);
		CreateKey(anorrl_place, _T("ShellNew"), NULL);

		// arlx
		CRegKey arlx = CreateKey(classesKey, _T(".arlx"), _T("ANORRL.Place"));
		CreateKey(CreateKey(arlx, _T("ANORRL.Place"), NULL), _T("ShellNew"), NULL);


		CRegKey arlm = CreateKey(classesKey, _T(".arlm"), _T("ANORRL.Model"));
		CRegKey anorrl_model = CreateKey(arlm, _T("ANORRL.Model"), NULL);
		CreateKey(anorrl_place, _T("ShellNew"), NULL);

		CRegKey arlmx = CreateKey(classesKey, _T(".arlmx"), _T("ANORRL.Model"));
		CreateKey(CreateKey(arlmx, _T("ANORRL.Model"), NULL), _T("ShellNew"), NULL);
	}

    // register file types
	{
        // ANORRL.Place
		CRegKey anorrl_place = CreateKey(classesKey, _T("ANORRL.Place"), _T("ANORRL Place"));

		CRegKey defaultIcon = CreateKey(
            anorrl_place, 
            _T("DefaultIcon"), 
            format_string(_T("%s%s,0"),programDirectory().c_str(),ANORRLStudioAppFileName).c_str() );

		CRegKey shell = CreateKey(anorrl_place, _T("shell"), NULL);
		CRegKey open = CreateKey(shell, _T("Open"), _T("Open"));

        std::wstring commandline = format_string(
            _T("\"%s%s\" %s \"%%1\""), 
            programDirectory().c_str(), 
            GetBootstrapperFileName().c_str(),
            convert_s2w(SharedLauncher::IDEArgument).c_str() );

		CRegKey command = CreateKey(open,_T("command"),commandline.c_str());
	}

	{
		// ANORRL.Model
		CRegKey anorrl_model = CreateKey(classesKey, _T("ANORRL.Model"), _T("ANORRL Model"));

		CRegKey defaultIcon = CreateKey(
			anorrl_model,
			_T("DefaultIcon"),
			format_string(_T("%s%s,0"), programDirectory().c_str(), ANORRLStudioAppFileName).c_str());

		CRegKey shell = CreateKey(anorrl_model, _T("shell"), NULL);
		CRegKey open = CreateKey(shell, _T("Open"), _T("Open"));

		std::wstring commandline = format_string(
			_T("\"%s%s\" %s \"%%1\""),
			programDirectory().c_str(),
			GetBootstrapperFileName().c_str(),
			convert_s2w(SharedLauncher::IDEArgument).c_str());

		CRegKey command = CreateKey(open, _T("command"), commandline.c_str());
	}
}

void BootstrapperStudio::unregisterFileTypes()
{
	unregisterFileTypes(classesKey);
}

void BootstrapperStudio::unregisterFileTypes(HKEY ckey)
{
	DeleteKey(logger, classesKey, _T(".arl"));
	DeleteKey(logger, classesKey, _T(".arlm"));
	DeleteKey(logger, classesKey, _T("ANORRL.Place"));
	DeleteKey(logger, classesKey, _T("ANORRL.Model"));
}

void BootstrapperStudio::DoInstallApp()
{
	LOG_ENTRY("BootstrapperStudio::DoInstallApp");
	const bool isUpdating = !queryInstalledVersion().empty();

	validateAndFixChromeState();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - set install key");
	CRegKey installKey = CreateKey(isPerUser() ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE, GetRegistryPath().c_str(), (programDirectory() + BootstrapperStudioFileName).c_str());
	LOG_ENTRY("BootstrapperStudio::DoInstallApp - set install host key value");
	throwHRESULT(installKey.SetStringValue(_T("install host"), convert_s2w(InstallHost()).c_str()), "Failed to set install host key value");
	CheckCancel();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - deploying studio bootstrapper");
	deploySelf(true);
	CheckCancel();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - DeployComponents()");
	DeployComponents(isUpdating, true);
	CheckCancel();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - writeAppSettings()");
	writeAppSettings();
	CheckCancel();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - RegisterElevationPolicy");
	std::wstring dir = programDirectory();
	RegisterElevationPolicy(ANORRLStudioAppFileName, dir.c_str());
	CheckCancel();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - registerFileTypes()");
	registerFileTypes();

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - RegisterProtocolHandler()");
	RegisterProtocolHandler(GetProtocolHandlerUrlScheme(), programDirectory() + BootstrapperStudioFileName, GetRegistryPath());

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - registerUninstall");
	RegisterUninstall(_T(STUDIOLINKNAME_CUR));

	try
	{
		// Force creation of new shortcuts if they had an old one (now deleted), or if it's an install
		CreateShortcuts(!isUpdating, _T(STUDIOLINKNAME_CUR), BootstrapperStudioFileName, _T("-ide"));
	}
	catch (std::exception &)
	{
		LOG_ENTRY("BootstrapperStudio::DoInstallApp - CreateShortcuts failed");
	}

	//lets clean up stuff from old temp beta bootstrapper - even if it was not uninstalled
	try
	{
		LOG_ENTRY("Cleaning up old beta leftovers");

		LOG_ENTRY("Looking for old beta programs link folder");
		std::wstring shortcuts = FileSystem::getSpecialFolder(isPerUser() ? FileSystem::ANORRLUserPrograms : FileSystem::ANORRLCommonPrograms, false, NULL, false);
		shortcuts += _T("ANORRLBeta\\");
		if (FileSystem::IsFolderExists(shortcuts.c_str())) 
		{
			deleteDirectory(shortcuts, false);
		}

		LOG_ENTRY("Looking for old beta data folder");
		std::wstring oldData = FileSystem::getSpecialFolder(isPerUser() ? FileSystem::ANORRLUserApplicationData : FileSystem::ANORRLProgramFiles, false, "StudioBetaVersions");
		if (FileSystem::IsFolderExists(oldData.c_str())) 
		{
			deleteDirectory(oldData, false);
		}

		LOG_ENTRY("Deleting old beta uninstall entry");
		CRegKey keyProductCode = CreateKey(isPerUser() ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE, _T("Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"), NULL);
		DeleteKey(logger, keyProductCode, _T("{6B64A6DF-79A4-418A-9A30-C7CFFAB603E9}"));
	}
	catch (std::runtime_error &e)
	{
		LOG_ENTRY1("Exception during old beta cleanup: %s", e.what());
	}

	LOG_ENTRY("BootstrapperStudio::DoInstallApp - set version key value");
	throwHRESULT(installKey.SetStringValue(_T("version"), convert_s2w(InstallVersion()).c_str()), "Failed to set version key value");
	setCurrentVersion(logger, isPerUser(), getStudioCode().c_str(), convert_s2w(InstallVersion()).c_str(), convert_s2w(BaseHost()).c_str());
}

void BootstrapperStudio::DoUninstallApp(CRegKey &hk)
{
	LOG_ENTRY("BootstrapperStudio::DoUninstallApp");

	LOG_ENTRY("BootstrapperStudio::DoUninstallApp - unregisterFileTypes()");
	unregisterFileTypes();

	LOG_ENTRY("BootstrapperStudio::DoUninstallApp - UnregisterProtocolHandler");
	UnregisterProtocolHandler(GetProtocolHandlerUrlScheme());

	LOG_ENTRY("BootstrapperStudio::DoUninstallApp - deleteCurVersionKeys");
	deleteCurVersionKeys(logger, isPerUser(), getStudioCode().c_str());

	LOG_ENTRY("BootstrapperStudio::DoUninstallApp - redirect to original installer");

	std::wstring exePath = baseProgramDirectory(isPerUser()) + _T(STUDIOBOOTSTAPPERNAMEBETA);

	// reset shortcuts to player's studio launcher
    createANORRLShortcut(logger,isPerUser(),_T(STUDIOLINKNAME_CUR),exePath.c_str(),_T("-ide"),false,false);
	createANORRLShortcut(logger,isPerUser(),_T(STUDIOLINKNAME_CUR),exePath.c_str(),_T("-ide"),true,false);

    // reset key so that shared launcher will run player's studio launcher instead
    std::wstring progPath = baseProgramDirectory(isPerUser()) + _T(STUDIOBOOTSTAPPERNAMEBETA);
    CRegKey installKey = CreateKey(hk, getStudioRegistryPath().c_str(), progPath.c_str());

    // delete the current version info
    installKey.DeleteValue(_T("version"));
}

bool BootstrapperStudio::ProcessArg(wchar_t** args, int &pos, int count)
{
    return SharedLauncher::parseEditCommandArg(args,pos,count,editArgs);
}


static std::wstring getValue(const std::map<std::wstring, std::wstring>& argMap, const std::wstring& key)
{
	std::map<std::wstring, std::wstring>::const_iterator iter = argMap.find(key);
	if (iter != argMap.end())
		return iter->second;

	return _T("");
}

bool BootstrapperStudio::ProcessProtocolHandlerArgs(const std::map<std::wstring, std::wstring>& argMap)
{
	std::wstring appArg = getValue(argMap, _T("launchmode"));
	if (appArg == _T("build"))
		editArgs.launchMode = SharedLauncher::BuildArgument;
	else if (appArg == _T("ide"))
		editArgs.launchMode = SharedLauncher::IDEArgument;

	std::wstring scriptUrl = getValue(argMap, _T("script"));
	if (scriptUrl.length() > 0)
	{
		TCHAR decodedUrl [1024]; 
		memset (decodedUrl, 0, sizeof (decodedUrl)); 
		DWORD dwUrlLength; 
		ATL::AtlUnescapeUrl(scriptUrl.c_str(), decodedUrl, &dwUrlLength, 1024);

		editArgs.script = convert_w2s(decodedUrl);
		LOG_ENTRY1("BootstrapperStudio::ProcessProtocolHandlerArgs: scriptUrl, value = %s", editArgs.script.c_str());
	}
	
	editArgs.authUrl = "https://" + BaseHost() + "/Login/Negotiate.ashx";
	LOG_ENTRY1("BootstrapperStudio::ProcessProtocolHandlerArgs: AuthUrl, value = %s", editArgs.authUrl.c_str());

	std::wstring authTicket = getValue(argMap, _T("gameinfo"));
	if (authTicket.length() > 0)
	{
		editArgs.authTicket = convert_w2s(authTicket);
		LOG_ENTRY1("BootstrapperStudio::ProcessProtocolHandlerArgs: gameInfo, value = %s", editArgs.authTicket.c_str());
	}

	std::wstring avatar = getValue(argMap, _T("avatar"));
	if (avatar == _T("true") || avatar == _T(""))
		editArgs.avatarMode = SharedLauncher::AvatarModeArgument;

	if (BrowserTrackerId().length() > 0)
	{
		editArgs.browserTrackerId = BrowserTrackerId();
		LOG_ENTRY1("BootstrapperStudio::ProcessProtocolHandlerArgs = browserTrackerId, value = %s", editArgs.browserTrackerId.c_str());
	}

	GUID g1 = {0};
	HRESULT hr = CoCreateGuid(&g1);
	TCHAR guidString[MAX_PATH];
	swprintf(guidString, MAX_PATH, _T("RBX-%d-%d-%d-%d%d%d%d%d%d%d%d"), g1.Data1, g1.Data2, g1.Data3, g1.Data4[0], g1.Data4[1], g1.Data4[2], g1.Data4[3], g1.Data4[4], g1.Data4[5], g1.Data4[6], g1.Data4[7]);
	editArgs.readyEvent = convert_w2s(guidString);
	syncGameStartEvent.Create(NULL, FALSE, FALSE, convert_s2w(editArgs.readyEvent).c_str());

	return true;
}
