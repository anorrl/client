using System;
using System.Linq;
using System.IO;

namespace ARL
{
    class Program
    {
        static void Main(string[] args)
        {
            if (!File.Exists("settings.json"))
                throw new Exception("Configuration file missing! (settings.json)");
            Configuration config = JSONHelper.From<Configuration>(File.ReadAllText("settings.json"));
            
            //string[] files = Directory.GetFiles(@"C:\dazai\Build\ACCService\Win32\Release", "*.*", SearchOption.TopDirectoryOnly);
            //files.ToList().ForEach(i => Console.WriteLine(i.ToString()));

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

            if (!isNumeric || !Enum.IsDefined(typeof(ProjectType), projectSelectionInput))
                Utils.ExitError("Failed to parse input.");

            projectType = (ProjectType)projectSelectionInput;
            Console.Write(projectType);

            Console.Write("Are you sure you want to continue? (Y/N) ");
            if (Utils.GetKey().ToLower() != "y")
                Utils.ExitError("", 0, false);


        }
    }
}
