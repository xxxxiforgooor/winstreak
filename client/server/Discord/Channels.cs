namespace server
{
    public class Channels
    {
        public static ulong Command = 1485815128078287059;

        public class Auth
        {
            public static ulong Success = 1485815128078287061;
            public static ulong Activated = 1485815128078287062;
            public static ulong HwidMismatch = 1485815128078287063;
            public static ulong HwidUpdated = 1485815128078287064;
            public static ulong Expired = 1485815128078287065;
            public static ulong NotFound = 1485815128078287066;
            public static ulong VersionMismatch = 1485815128078287067;
        }
        public class Server
        {
            public static ulong LoaderReports = 1485815128640458853;
            public static ulong ServerErrors = 1485815128640458854;
        }
    }
}