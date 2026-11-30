using System;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;

namespace ARL
{
    class Utils
    {
        private static string path = null;
        private static string deployPath = null;

        public static void SetPath(string _path)
        {
            path = _path;
        }

        public static string GetPath()
        {
            return path;
        }

        public static void SetDeployPath(string _path)
        {
            deployPath = _path;

            if (!deployPath.EndsWith("\\"))
                deployPath += "\\";
            
            if (!Directory.Exists(deployPath))
                Directory.CreateDirectory(deployPath);
            else
                Console.WriteLine("\nSo this path already exists...\n");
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
            //File.GetAttributes(data.Path).HasFlag(FileAttributes.Directory)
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
                    Console.WriteLine(zipPath);
                    archive.CreateEntryFromFile(fPath, zipPath);
                }
            }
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

        public static void CreateAppZip(ProjectType type)
        {
            CreateZipFromFiles(GetZipFromType(type), new string[]{
                GetPath(@"ssl\cacert.pem"),
                GetExePath(type),
                GetPath("ReflectionMetadata.xml")
            }, GetPath());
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
