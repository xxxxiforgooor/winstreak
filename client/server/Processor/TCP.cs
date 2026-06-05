using System;
using System.Collections.Concurrent;
using System.Linq;
using System.Text;
using Newtonsoft.Json.Linq;

namespace server
{
    public class TCP
    {
        public static SimpleTcpServer server;

        private static readonly ConcurrentDictionary<string, StringBuilder> RelayBuffers =
            new ConcurrentDictionary<string, StringBuilder>();

        public static void SendString(string ipPort, string msg)
        {
            server.Send(ipPort, msg);
        }

        public static void ClientDisconnected(object sender, ConnectionEventArgs e)
        {
            RelayBuffers.TryRemove(e.IpPort, out _);
        }

        private static bool TryParseRelayLicenseRequest(string ipPort, string chunk, out string licenseKey)
        {
            licenseKey = null;

            var buffer = RelayBuffers.GetOrAdd(ipPort, _ => new StringBuilder());
            buffer.Append(chunk);

            string data = buffer.ToString();
            int newlineIndex = data.IndexOf('\n');
            if (newlineIndex < 0)
                return false;

            RelayBuffers.TryRemove(ipPort, out _);

            licenseKey = data.Substring(0, newlineIndex).Trim();
            if (string.IsNullOrEmpty(licenseKey) || licenseKey.Length > 128)
                return false;

            if (licenseKey.Any(c => !char.IsLetterOrDigit(c) && c != '-' && c != '_'))
                return false;

            return true;
        }

        private static void HandleRelayVerification(string licenseKey, string ipPort)
        {
            try
            {
                var result = LicenseManager.VerifyRelayLicense(licenseKey);
                string response = result.Success
                    ? $"success|{result.TimeRemaining}\n"
                    : "failed\n";

                if (result.Success)
                {
                    ConsoleLogger.Log(
                        "RELAY-VERIFY",
                        ConsoleColor.Green,
                        ("License Key", licenseKey),
                        ("Time Remaining", result.TimeRemaining),
                        ("IP", ipPort));
                }
                else
                    ConsoleLogger.Log("RELAY-VERIFY", ConsoleColor.Red, ("License Key", licenseKey), ("IP", ipPort));

                SendString(ipPort, response);
            }
            catch (Exception ex)
            {
                ErrorLogger.Log(ex, $"Relay verification from {ipPort}");
                SendString(ipPort, "failed\n");
            }
            finally
            {
                RelayBuffers.TryRemove(ipPort, out _);
                server.DisconnectClient(ipPort);
            }
        }

        public static async void DataReceived(object sender, DataReceivedEventArgs e)
        {
            try
            {
                string receivedData = Encoding.UTF8.GetString(e.Data);

                if (TryParseRelayLicenseRequest(e.IpPort, receivedData, out string relayLicenseKey))
                {
                    HandleRelayVerification(relayLicenseKey, e.IpPort);
                    return;
                }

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
