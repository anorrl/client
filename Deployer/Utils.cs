using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;

namespace ARL
{
    class Utils
    {
        private static string path = null;
        private static string deployPath = null;

        private static Dictionary<string, string> arlManifest;
        
        public static void SetPath(string _path)
        {
            path = _path;
        }

        public static string GetPath()
        {
            return path;
        }

        public static bool SetDeployPath(string _path)
        {
            deployPath = _path;

            if (!deployPath.EndsWith("\\"))
                deployPath += "\\";

            if (!Directory.Exists(deployPath))
            {
                Directory.CreateDirectory(deployPath);
                return true;
            }

            else
                return false;
        }

        public static string GetDeployPath()
        {
            return deployPath;
        }

        public static string GetProjectTypeTitle(ProjectType type)
        {
            switch (type)
            {
                case ProjectType.WEBSERVICE:
                    return "ACCService";
                case ProjectType.PLAYER:
                    return "Player";
                case ProjectType.STUDIO:
                    return "Studio";
                default:
                    return null;
            }
        }

        public static string GetAppFromType(ProjectType type)
        {
            switch (type)
            {
                case ProjectType.WEBSERVICE:
                    return "ACCService";
                case ProjectType.PLAYER:
                    return "ANORRLPlayerBeta";
                case ProjectType.STUDIO:
                    return "ANORRLStudioBeta";
                default:
                    return null;
            }
        }
        public static string GetInstallerNameFromType(ProjectType type)
        {
            switch (type)
            {
                case ProjectType.WEBSERVICE:
                    return "ACCService";
                case ProjectType.PLAYER:
                    return "Client";
                case ProjectType.STUDIO:
                    return "Studio";
                default:
                    throw new Exception();
            }
        }

        public static string GetInstallerExeNameFromType(ProjectType type)
        {
            switch (type)
            {
                //case ProjectType.WEBSERVICE:
                //    return null;
                case ProjectType.PLAYER:
                    return "ANORRLPlayerLauncher.exe";
                case ProjectType.STUDIO:
                    return "ANORRLStudioLauncher.exe";
                case ProjectType.WEBSERVICE:
                    return "ANORRLACCLauncher.exe";
                default:
                    throw new Exception();
            }
        }

        public static string GetZipFromType(ProjectType type)
        {
            switch (type)
            {
                case ProjectType.WEBSERVICE:
                    return "ACCService.zip";
                case ProjectType.PLAYER:
                    return "ANORRLPlayer.zip";
                case ProjectType.STUDIO:
                    return "ANORRLStudio.zip";
                default:
                    return null;
            }
        }

        public static void ExitError(string message = "", int code = 0, bool readKey = true)
        {
            Console.WriteLine(message);
            if(readKey)
                Console.ReadKey();
            Environment.Exit(0);
        }

        public static string GetKey()
        {
            return Console.ReadKey().KeyChar.ToString();
        }

        public static void CreateZipFromFiles(string fileName, string[] files,  string exclPath)//string[] exclude = null)
        {
            Console.Write(string.Format("\nCreating {0} ... ", fileName));
            using (ZipArchive archive = ZipFile.Open(GetDeployPath(fileName), ZipArchiveMode.Create))
            {
                foreach (string fPath in files)
                {
                    if (File.GetAttributes(fPath).HasFlag(FileAttributes.Directory))
                        continue;

                    /*bool hasExclude = false;
                    if(exclude != null)
                        foreach(string path in exclude)
                        {
                            if (fPath.IndexOf(path) != -1)
                            {
                                hasExclude = true;
                                break;
                            }
                        }

                    if (hasExclude)
                        continue;*/

                    string zipPath = fPath.Substring(exclPath.Length + (exclPath.EndsWith("\\") ? 0 : 1));
                    archive.CreateEntryFromFile(fPath, zipPath);
                }
            }
            Console.Write("Done!");
        }

        public static string GetPath(string fileName)
        {
            return path + fileName;
        }

        public static string GetDeployPath(string fileName)
        {
            return deployPath + fileName;
        }

        public static string GetExePath(ProjectType type)
        {
            return GetPath(GetAppFromType(type) + ".exe");
        }

        public static string GetInstallerProxyPath(string format, string proxy, string dll, string installerPath)
        {
            return string.Format(format, installerPath, proxy, dll);
        }

        public static string GetInstallerExePath(ProjectType type, string format, string installerPath)
        {
            return string.Format(format, installerPath, "Bootstrapper" + GetInstallerNameFromType(type), GetInstallerExeNameFromType(type));
        }

        public static void CreateAppZip(ProjectType type)
        {
            List<string> paths = new List<string>(){
                GetPath(@"ssl\cacert.pem"),
                GetExePath(type),
                GetPath("ReflectionMetadata.xml")
            };
            if(type == ProjectType.STUDIO)
                paths.Add(GetPath("ANORRLStudioRibbon.xml"));
            if (type == ProjectType.WEBSERVICE)
            {
                paths.Clear();
                paths = new List<string>(){
                    GetPath(@"ssl\cacert.pem"),
                    GetExePath(type),
                };
            }
                

            CreateZipFromFiles(GetZipFromType(type), paths.ToArray(), GetPath()); 
        }

        public static string getManifestAsTxt()
        {
            string result = "";
            foreach(KeyValuePair<string, string> pair in arlManifest)
            {
                result += pair.Key + "\n";
                result += pair.Value + "\n";
            }

            return result.Trim();
        }

        public static void addFilesToManifest(string[] files, string exclPath)
        {
            if (arlManifest == null)
                arlManifest = new Dictionary<string, string>();

            foreach (string file in files)
            {
                addManifest(file, file.Substring(exclPath.Length + (exclPath.EndsWith("\\") ? 0 : 1)));
            }
        }

        private static void addManifest(string fileName, string formatFileName)
        {
            if (arlManifest == null)
                arlManifest = new Dictionary<string, string>();

            arlManifest.Add(formatFileName, CalculateMD5(fileName));
        }

        public static string CalculateMD5(string filename)
        {
            using (var md5 = MD5.Create())
            {
                using (var stream = File.OpenRead(filename))
                {
                    var hash = md5.ComputeHash(stream);
                    return BitConverter.ToString(hash).Replace("-", "").ToLowerInvariant();
                }
            }
        }
    }
}
