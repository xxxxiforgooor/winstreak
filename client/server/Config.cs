using System;
using System.IO;
using Newtonsoft.Json;

namespace server
{
    public static class Config
    {
        public static class Globals
        {
            public static string LoaderVersion = "1.0.0";
            public static string IoctlCode = "980893784";
            public static string DriverKey = "e6f905d";
        }

        public static class Discord
        {
            public static string BotToken = "MTQ4NTgxNTQzMjUxNzY0ODQzNA.GH1eLJ.XPY_Nfopy-nIUtzSnZDgr_Q_5kJeOktAP87R64"; //bok
        }

        public static class Server
        {
            public static string IpPort = "5.133.102.145:8128";
        }

        public static class AuthVariables
        {
            public static string Separator = "\x01\x02\x03\x04\x05";
            public class Replies
            {
                public static string Login = "C%W=j/MfC!G*],9@--";
                public static string Custom = "zHme7XDrBd4HxE8r74";
            }
        }

        static Config()
        {
            LoadConfig();
        }

        private static void LoadConfig()
        {
            try
            {
                if (!File.Exists("config.json"))
                    return;

                var json = File.ReadAllText("config.json");
                var config = JsonConvert.DeserializeObject<dynamic>(json);

                if (config?.LoaderVersion != null)
                    Globals.LoaderVersion = config.LoaderVersion.ToString();

            }
            catch (Exception)
            {

            }
        }
    }
}
