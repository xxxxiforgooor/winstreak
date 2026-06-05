using System;
using System.Text;
using Newtonsoft.Json.Linq;

namespace server
{
    public class TCP
    {
        public static SimpleTcpServer server;

        public static void SendString(string ipPort, string msg)
        {
            server.Send(ipPort, msg);
        }

        public static async void DataReceived(object sender, DataReceivedEventArgs e)
        {
            try
            {
                string receivedData = Encoding.UTF8.GetString(e.Data);

                string incomingData = string.Empty;
                try
                {
                    incomingData = StringCrypt.Decrypt(receivedData);
                }
                catch
                {
                    SendString(e.IpPort, "Synchronize your computer time");
                    return;
                }

                JObject payload;
                try
                {
                    payload = JObject.Parse(incomingData);
                }
                catch (Exception)
                {
                    SendString(e.IpPort, "Synchronize your computer time");
                    return;
                }

                var action = payload.Value<string>("action");
                if (string.IsNullOrWhiteSpace(action))
                {
                    SendString(e.IpPort, "Synchronize your computer time");
                    return;
                }

                if (action == "login")
                {
                    var result = await Processor.HandleLoginAsync(payload, e.IpPort);
                    SendString(e.IpPort, result);
                    return;
                }
            }
            catch (Exception ex)
            {
                ErrorLogger.Log(ex, $"TCP.DataReceived from {e.IpPort}");
                SendString(e.IpPort, "An error occurred");
            }
        }
    }
}
