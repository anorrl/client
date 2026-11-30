using System;

namespace ARL
{
    class Utils
    {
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
    }
}
