using System;
using System.Linq;
using System.IO;
using System.Security.Cryptography;
using System.Diagnostics;
using System.Collections.Generic;

namespace ARL
{
    class Program
    {
        static Configuration config;
        static void Main(string[] args)
        {
            if (!File.Exists("settings.json"))
                throw new Exception("Configuration file missing! (settings.json)");
            config = JSONHelper.From<Configuration>(File.ReadAllText("settings.json"));
            
            

            Console.WriteLine("========= SELECT PROJECT TYPE =========");
            foreach(ProjectType pType in Enum.GetValues(typeof(ARL.ProjectType)))
                Console.WriteLine(string.Format("  {0}. {1}", Convert.ToInt16(pType)+1, Utils.GetProjectTypeTitle(pType)));
            Console.WriteLine("=======================================");
           
            Console.WriteLine();
            
            Console.Write("\nSelect project to deploy (1-3): ");
            string projectInputKeyInfo = Utils.GetKey();
            Console.WriteLine();
           
            int projectSelectionInput; ProjectType projectType;
            
            bool isNumeric = int.TryParse(projectInputKeyInfo, out projectSelectionInput);

            if (!isNumeric || !(projectSelectionInput-1 >= 0 && projectSelectionInput-1 <= 2))
                Utils.ExitError("Failed to parse input.");

            Console.WriteLine((projectSelectionInput - 1) + "\n");
            projectType = (ProjectType)(projectSelectionInput-1);
            
            Console.Write("Are you sure you want to continue? (Y/N) ");
            if (Utils.GetKey().ToLower() != "y")
                Utils.ExitError("", 0, false);
            Console.WriteLine("\n");

            string path = string.Format(config.BuildSelectionFormat, config.BuildDirectory + Utils.GetProjectTypeTitle(projectType)+"\\");
            Console.WriteLine(path);
            Utils.SetPath(path);

            string appMD5 = Utils.CalculateMD5(Utils.GetExePath(projectType));
            Utils.SetDeployPath("version-" + appMD5.Substring(0,16));
            
            Utils.CreateAppZip(projectType);
            Utils.CreateZipFromFiles("Libraries.zip", Directory.GetFiles(path, "*.dll"), path);
            Utils.CreateZipFromFiles("shaders.zip", Directory.GetFiles(config.ClientDirectory+"shaders", "*.pack"), config.ClientDirectory+"shaders");
            CreateContentZip("avatar");
            CreateContentZip("configs");
            CreateContentZip("fonts");
            CreateContentZip("particles");
            CreateContentZip("retros");
            if (projectType != ProjectType.PLAYER)
                CreateContentZip("scripts");
            CreateContentZip("sky");
            CreateContentZip("sounds");
            CreateContentZip("textures");

            CreatePlatformContentZip("textures");
            CreatePlatformContentZip("terrain");

            if (projectType == ProjectType.STUDIO)
            {
                Utils.CreateZipFromFiles("BuiltInPlugins.zip", Directory.GetFiles(path + "BuiltInPlugins", "*.*", SearchOption.AllDirectories), "");
                Utils.CreateZipFromFiles("imageformats.zip", Directory.GetFiles(path + "BuiltInPlugins", "*.*", SearchOption.AllDirectories), "");
            }

            string version = FileVersionInfo.GetVersionInfo(Utils.GetExePath(projectType)).FileVersion.Replace(" ", "").Replace(".", ",").Replace(",",", ");
            string author = Environment.UserName;
            Console.WriteLine(version);
            Console.WriteLine(author);

            Dictionary<string, string> headerData = new Dictionary<string, string>();
            headerData.Add("action", "upload");
            headerData.Add("hash", appMD5);
            headerData.Add("version", version);
            headerData.Add("package_type", "blank");
            headerData.Add("hotfix", (!version.EndsWith("1")).ToString());
            headerData.Add("type", Utils.GetProjectTypeTitle(projectType));
            headerData.Add("uploader", author);
        }

        /*
        {
            "action": "upload",
            "hash": "v978ab882deff8abc773",
            "version": "22.09.2026",
            "package_type": "content-music",
            "hotfix": false
            "type": "Studio",
            "uploader": "kuro"
        }
        */


        static void CreateContentZip(string folder)
        {
            string contentFolder = config.ClientDirectory + "content\\" + folder;
            Utils.CreateZipFromFiles(string.Format("content-{0}.zip", folder), Directory.GetFiles(contentFolder, "*.*", SearchOption.AllDirectories), contentFolder);
        }

        static void CreatePlatformContentZip(string folder)
        {
            string contentFolder = config.ClientDirectory + "platformcontent\\pc\\" + folder;
            Utils.CreateZipFromFiles(string.Format("platformcontent-{0}.zip", folder), Directory.GetFiles(contentFolder, "*.*", SearchOption.AllDirectories), contentFolder);
        }

    }
}
