// BootstrapperClient.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "BootstrapperACCService.h"
#include "FileSystem.h"
#include "format_string.h"

#include <boost/filesystem.hpp>

#include "AtlPath.h"
#include "atlutil.h"
#include "Aclapi.h"
#include "Sddl.h"
#include "processinformation.h"

static Bootstrapper* newBootstrapper(HINSTANCE hInstance)
{
	return new BootstrapperACCService(hInstance);
}
int APIENTRY _tWinMain(HINSTANCE hInstance,
					   HINSTANCE hPrevInstance,
					   LPTSTR    lpCmdLine,
					   int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	return BootstrapperMain(hInstance,nCmdShow,&newBootstrapper);
}

BootstrapperACCService::BootstrapperACCService(HINSTANCE hInstance)
:Bootstrapper(hInstance)
{
	_regSubPath = _T("ANORRLReg");
	_regPath = _T("SOFTWARE\\") + _regSubPath;
	_versionGuidName = _T(VERSIONGUIDNAMERCC);

	::CoCreateGuid(&serviceGuid);
}

std::wstring BootstrapperACCService::GetRegistryPath() const
{
	return _regPath;
}

std::wstring BootstrapperACCService::GetRegistrySubPath() const
{
	return _regSubPath;
}

const wchar_t *BootstrapperACCService::GetVersionFileName() const
{
	return _versionFileName.c_str();
}

const wchar_t *BootstrapperACCService::GetGuidName() const
{
	return _versionGuidName.c_str();
}

const wchar_t *BootstrapperACCService::GetStartAppMutexName() const
{
	return _emptyString.c_str();
}

const wchar_t *BootstrapperACCService::GetBootstrapperMutexName() const
{
	return _emptyString.c_str();
}

const wchar_t* BootstrapperACCService::GetFriendlyName() const
{
    return _T("ACC Service");
}

bool BootstrapperACCService::ProcessArg(wchar_t** args, int &pos, int count)
{
	return false;
}

std::wstring BootstrapperACCService::programDirectory() const
{
	std::wstring dir = FileSystem::getSpecialFolder(FileSystem::ANORRLUserApplicationData, true, format_string("ACC-%08X%04X", serviceGuid.Data1, serviceGuid.Data2).c_str());
	if (dir.empty())
		throw std::runtime_error("Failed to create programDirectory");
	return dir;
}


bool BootstrapperACCService::EarlyInstall(bool isUninstall)
{
	if (isUninstall)
		uninstallService();
	else
		installService();

	return true;
}


void BootstrapperACCService::installService()
{
	boost::filesystem::remove_all(boost::filesystem::path(programDirectory()));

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
	

	deployer->deployVersionedFile(_T("ACCService.zip"), NULL, Progress(), true);
	deployer->deployVersionedFile(_T("ACC-Libraries.zip"), NULL, Progress(), true);

	deployer->deployVersionedFile(_T("ACC-content-avatar.zip"), _T("content\\avatar\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-configs.zip"), _T("content\\configs\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-particles.zip"), _T("content\\particles\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-retros.zip"), _T("content\\retros\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-sky.zip"), _T("content\\sky\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-sounds.zip"), _T("content\\sounds\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-textures.zip"), _T("content\\textures\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-content-scripts.zip"), _T("content\\scripts\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-platformcontent-textures.zip"), _T("PlatformContent\\pc\\textures\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-platformcontent-terrain.zip"), _T("PlatformContent\\pc\\terrain\\"), Progress(), true);
	deployer->deployVersionedFile(_T("ACC-shaders.zip"), _T("shaders\\"), Progress(), true);

	writeAppSettings();

	//First stop/uninstall the old ACCService.exe
	//std::wstring prog = programDirectory() + _T("ACCService.exe");
	//CProcessInformation pi;
	//CreateProcess(prog.c_str(), _T("-stop -uninstall"), pi);
	//if (WAIT_TIMEOUT==pi.WaitForSingleObject(30*1000))
	//	throw std::runtime_error("ACCService.exe -stop -uninstall timed out");
	
	// Write the installation dir to the registry
	const TCHAR rbxRegPath[] = _T("Software\\kuro.remover\\ANORRL");
	CRegKey pathKey;
	pathKey.Create(HKEY_CURRENT_USER, rbxRegPath);
	if (pathKey.m_hKey == NULL)
		throw std::runtime_error("Unable to create/open reg key: 'Software\\kuro.remover\\ANORRL'");

	LONG res = pathKey.SetStringValue(_T("ACCServicePath"), (LPCTSTR)ProgramDirectory().c_str());
	if (res != ERROR_SUCCESS)
		throw std::runtime_error("Failed writing to registry: 'Software\\kuro.remover\\ANORRL\\ACCServicePath'");
}
void BootstrapperACCService::uninstallService()
{
	boost::filesystem::remove_all(boost::filesystem::path(programDirectory()));
	/*CProcessInformation pi;
	CreateProcess((programDirectory() + _T("ACCService.exe")).c_str(), _T("-Stop -Uninstall"), pi);

	if (WAIT_TIMEOUT==pi.WaitForSingleObject(10*1000))
		throw std::runtime_error("ACCService.exe -Stop -Uninstall timed out");*/
}


#define	KEY_LEN	256
#define VERSION	3	
static bool GetDotNetFramework(TCHAR *fwVersion)
{
	HKEY hKey;
	DWORD dwIndex = 0;
	DWORD cbName = KEY_LEN;
	TCHAR sz[KEY_LEN];
	bool result = false;

	try
	{
		if(ERROR_SUCCESS == ::RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("SOFTWARE\\Microsoft\\.NETFramework\\policy"), 0, KEY_READ, &hKey))
		{
			// Iterate through all subkeys
			while ((ERROR_NO_MORE_ITEMS != ::RegEnumKeyEx(hKey, dwIndex, sz, &cbName, NULL, NULL, NULL, NULL)))
			{
				if(!_tcsnicmp(sz, _T("V"), 1))
					_tcsncpy_s(fwVersion, VERSION + 1, sz+1, VERSION + 1);
				dwIndex++;
				cbName = KEY_LEN;
			}
			::RegCloseKey(hKey);
			printf("Fraemwork version found: %s\n", fwVersion);
			result = true;
		}
		else
			result = false;
		return result;
	}
	catch(...)
	{
		return false;
	}
}
static bool CompareDotNetFrameWorkVersions(TCHAR *existing, TCHAR *required)
{
	int existingMajor = _wtoi(existing);
	int existingMinor = _wtoi(existing+2);
	int requiredMajor = _wtoi(required);
	int requiredMinor = _wtoi(required+2);
	bool result = false;

	// very simple comparison algorithm, really
	if(requiredMajor < existingMajor)
		result = true;
	else if(requiredMajor == existingMajor && requiredMinor <= existingMinor)
		result = true;
	else
		result = false;
	return result;
}