using System;
using System.Linq;
using System.IO;
using System.Security.Cryptography;
using System.Diagnostics;
using System.Collections.Generic;
using System.Net;
using Newtonsoft.Json;
using System.Text;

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
            foreach (ProjectType pType in Enum.GetValues(typeof(ARL.ProjectType)))
                Console.WriteLine(string.Format("  {0}. {1}", Convert.ToInt16(pType) + 1, Utils.GetProjectTypeTitle(pType)));
            Console.WriteLine("=======================================");

            Console.WriteLine();

            Console.Write("\nSelect project to deploy (1-3): ");
            string projectInputKeyInfo = Utils.GetKey();
            Console.WriteLine();

            int projectSelectionInput; ProjectType projectType;
            bool isNumeric = int.TryParse(projectInputKeyInfo, out projectSelectionInput);

            if (!isNumeric || !(projectSelectionInput - 1 >= 0 && projectSelectionInput - 1 <= 2))
                Utils.ExitError("Failed to parse input.");

            projectType = (ProjectType)(projectSelectionInput - 1);

            Console.Write("Are you sure you want to continue? (Y/N) ");
            if (Utils.GetKey().ToLower() != "y")
                Utils.ExitError("", 0, false);
            Console.WriteLine("\n");

            string path = string.Format(config.BuildSelectionFormat, config.BuildDirectory + Utils.GetProjectTypeTitle(projectType) + "\\");
            Utils.SetPath(path);

            string installerPath = string.Format(config.InstallerDirectory, config.ClientDirectory);
            string installerExePath = Utils.GetInstallerExePath(projectType, config.InstallerSelectionFormat, installerPath);


            string appMD5 = Utils.CalculateMD5(Utils.GetExePath(projectType));

            if (Utils.SetDeployPath("version-" + appMD5.Substring(0, 16)))
            {
                Utils.CreateAppZip(projectType);
                Utils.CreateZipFromFiles("Libraries.zip", Directory.GetFiles(path, "*.dll"), path);
                Utils.CreateZipFromFiles("shaders.zip", Directory.GetFiles(config.ClientDirectory + "shaders", "shaders*.*"), config.ClientDirectory + "shaders");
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
                    Utils.CreateZipFromFiles("BuiltInPlugins.zip", Directory.GetFiles(path + "BuiltInPlugins", "*.*", SearchOption.AllDirectories), path + "BuiltInPlugins");
                    Utils.CreateZipFromFiles("imageformats.zip", Directory.GetFiles(path + "imageformats", "*.*", SearchOption.AllDirectories), path + "imageformats");
                }

                if(projectType != ProjectType.WEBSERVICE)
                    File.Copy(installerExePath, Utils.GetDeployPath(Path.GetFileName(installerExePath)));

                if(projectType == ProjectType.PLAYER) { 
                    Utils.CreateZipFromFiles(
                        "ANORRLProxy.zip",
                        new string[] { Utils.GetInstallerProxyPath(config.InstallerSelectionFormat, "ANORRLProxy", "ANORRLProxy.dll", installerPath) },
                        Utils.GetInstallerProxyPath(config.InstallerSelectionFormat, "ANORRLProxy", "", installerPath)
                    );
                    Utils.CreateZipFromFiles(
                       "NPANORRLProxy.zip",
                       new string[] { Utils.GetInstallerProxyPath(config.InstallerSelectionFormat, "NPANORRLProxy", "NPANORRLProxy.dll", installerPath) },
                       Utils.GetInstallerProxyPath(config.InstallerSelectionFormat, "NPANORRLProxy", "", installerPath)
                    );
                }
            }

            PopulateManifest(projectType);

            File.WriteAllText(Utils.GetDeployPath("arlManifest.txt"), Utils.getManifestAsTxt());

            Console.WriteLine();

            string version          = GetFileVersionString(Utils.GetExePath(projectType));
            string launcher_version = GetFileVersionString(installerExePath);
            string author = Environment.UserName;

            using (WebClient client = new WebClient())
            {
                client.Headers.Add("Arl-Deployer-Key", config.DeployerKey);
                foreach (string file in Directory.GetFiles(Utils.GetDeployPath()))
                {
                    var headers = new
                    {
                        action = "upload",
                        hash = appMD5,
                        version = version,
                        launcher_version = launcher_version,
                        package_type = Path.GetFileName(file),
                        hotfix = !version.EndsWith("1"),
                        type = Utils.GetProjectTypeTitle(projectType),
                        uploader = author
                    };

                    if (client.Headers.Get("Arl-Deployer-Data") == null)
                        client.Headers.Add("Arl-Deployer-Data", Convert.ToBase64String(Encoding.ASCII.GetBytes(JsonConvert.SerializeObject(headers))));
                    else
                        client.Headers.Set("Arl-Deployer-Data", Convert.ToBase64String(Encoding.ASCII.GetBytes(JsonConvert.SerializeObject(headers))));

                    try
                    {
                        byte[] bytesResult = client.UploadFile(config.DeployUrl, file);
                        string result = Encoding.ASCII.GetString(bytesResult);
                        
                        Console.WriteLine(result.Trim().Length == 0 ? "Uploaded " + Path.GetFileName(file) : result);
                    }
                    catch (Exception e)
                    {
                        Console.WriteLine(e);
                        //break;
                    }

                }
            }

            Console.Write("Would you like to delete the deployed folder? (Y/N) ");
            if (Utils.GetKey().ToLower() != "n")
                Utils.ExitError("", 0, false);

            Directory.Delete(Utils.GetDeployPath(), true);

            Console.WriteLine("\n");
        }

        static void PopulateManifest(ProjectType type)
        {
            /*
            GetPath(@"ssl\cacert.pem"),
            GetExePath(type),
            GetPath("ReflectionMetadata.xml")
            */
            //Utils.CreateAppZip(projectType);
            //tils.CreateZipFromFiles("Libraries.zip", Directory.GetFiles(path, "*.dll"), path);

            AddBuildFileToManifest(Utils.GetAppFromType(type) + ".exe");
            if(type != ProjectType.WEBSERVICE)
                AddBuildFileToManifest("ReflectionMetadata.xml");
            AddBuildFileToManifest("ssl\\cacert.pem");
            AddBuildFolderToManifest("", "*.dll", SearchOption.TopDirectoryOnly);


            if (type == ProjectType.PLAYER)
            {
                AddInstallerFileToManifest("ANORRLProxy", "ANORRLProxy.dll");
                AddInstallerFileToManifest("NPANORRLProxy", "NPANORRLProxy.dll");
            }

            AddContentFolderToManifest("avatar");
            AddContentFolderToManifest("configs");
            AddContentFolderToManifest("fonts");
            AddContentFolderToManifest("particles");
            AddContentFolderToManifest("retros");
            if (type != ProjectType.PLAYER)
                AddContentFolderToManifest("scripts");
            AddContentFolderToManifest("sky");
            AddContentFolderToManifest("sounds");
            AddContentFolderToManifest("textures");

            AddPlatformContentFolderToManifest("textures");
            AddPlatformContentFolderToManifest("terrain");

            
            if(type == ProjectType.STUDIO)
            {
                AddBuildFolderToManifest("BuiltInPlugins");
                AddBuildFolderToManifest("imageformats");
            }

            AddClientFolderToManifest("shaders", "shaders*.*", SearchOption.TopDirectoryOnly);
        }

        static void AddClientFolderToManifest(string folder, string regex = "*.*", SearchOption option = SearchOption.AllDirectories)
        {
            Utils.addFilesToManifest(Directory.GetFiles(config.ClientDirectory + folder, regex, option), config.ClientDirectory);
        }

        static void AddBuildFolderToManifest(string folder, string regex = "*.*", SearchOption option = SearchOption.AllDirectories)
        {
            Utils.addFilesToManifest(Directory.GetFiles(Utils.GetPath() + folder, regex, option), Utils.GetPath());
        }

        static void AddBuildFileToManifest(string file)
        {
            Utils.addFilesToManifest(new string[] { Utils.GetPath() + file }, Utils.GetPath());
        }

        static void AddInstallerFileToManifest(string project, string file)
        {
            string installerPath = string.Format(config.InstallerDirectory, config.ClientDirectory);
            installerPath = string.Format(config.InstallerSelectionFormat, installerPath, project, "");
            Utils.addFilesToManifest(new string[] { installerPath + file }, installerPath);
        }



        static void AddContentFolderToManifest(string folder)
        {
            AddClientFolderToManifest("content\\" + folder);
        }

        static void AddPlatformContentFolderToManifest(string folder)
        {
            AddClientFolderToManifest("platformcontent\\pc\\" + folder);
        }

        static string GetFileVersionString(string path)
        {
           return FileVersionInfo.GetVersionInfo(path).FileVersion.Replace(" ", "").Replace(".", ",").Replace(",", ", ");
        }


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
