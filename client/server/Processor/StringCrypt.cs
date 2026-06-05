using System;
using System.Text;

namespace server
{
    public class StringCrypt
    {
        public static class Base64
        {
            public static string Encode(string input)
            {
                return Convert.ToBase64String(Encoding.UTF8.GetBytes(input));
            }

            public static string Decode(string input)
            {
                return Encoding.UTF8.GetString(Convert.FromBase64String(input));
            }
        }

        static string Cipher(string input, bool reverse)
        {
            long now = DateTimeOffset.UtcNow.ToUnixTimeSeconds();
            long adjusted = now + 10800;
            long block = adjusted / 21600;
            ulong hash = (ulong)block;
            hash = ((hash >> 16) ^ hash) * 0x45d9f3bUL;
            hash = ((hash >> 16) ^ hash) * 0x45d9f3bUL;
            hash = (hash >> 16) ^ hash;

            int[] key = new int[20];
            for (int i = 0; i < 20; i++)
                key[i] = (int)((hash >> (i + 1)) & 0xFF);

            int index = 0;
            int dir = reverse ? -1 : 1;
            var output = new StringBuilder(input.Length);

            for (int pos = 0; pos < input.Length; pos++)
            {
                char c = input[pos];
                char offset;
                int modBase;
                int shift;

                if (c >= 'A' && c <= 'Z')
                {
                    offset = 'A';
                    modBase = 26;
                    shift = reverse ? 23 : 3;
                }
                else if (c >= 'a' && c <= 'z')
                {
                    offset = 'a';
                    modBase = 26;
                    shift = reverse ? 23 : 3;
                }
                else if (c >= '0' && c <= '9')
                {
                    offset = '0';
                    modBase = 10;
                    shift = reverse ? 7 : 3;
                }
                else
                {
                    output.Append(c);
                    continue;
                }

                int positionKey = (pos * 17 + 23) % 256;
                int mixedKey = (key[index] + positionKey) % 256;
                int keyChar = dir * (mixedKey - (int)offset);

                int temp = (int)c + keyChar - (int)offset + shift;
                output.Append((char)(Mod(temp, modBase) + (int)offset));

                index = (index + 1) % 20;
            }

            return output.ToString();
        }

        static int Mod(int x, int m)
        {
            return (x % m + m) % m;
        }

        public static int[] EncryptionKey()
        {
            long now = DateTimeOffset.UtcNow.ToUnixTimeSeconds();
            long adjusted = now + 10800;
            long block = adjusted / 21600;
            ulong hash = (ulong)block;
            hash = ((hash >> 16) ^ hash) * 0x45d9f3bUL;
            hash = ((hash >> 16) ^ hash) * 0x45d9f3bUL;
            hash = (hash >> 16) ^ hash;

            int[] key = new int[20];
            for (int i = 0; i < 20; i++)
                key[i] = (int)((hash >> (i + 1)) & 0xFF);

            return key;
        }

        static string Reverse(string s)
        {
            char[] buf = s.ToCharArray();
            Array.Reverse(buf);
            return new string(buf);
        }

        public static string Encrypt(string data)
        {
            if (string.IsNullOrEmpty(data))
                return data;

            string s = data;

            s = Base64.Encode(s);
            s = Cipher(s, true);
            s = Reverse(s);
            s = Cipher(s, true);

            return s;
        }

        public static string Decrypt(string data)
        {
            if (string.IsNullOrEmpty(data))
                return data;

            string s = data;

            s = Cipher(s, false);
            s = Reverse(s);
            s = Cipher(s, false);
            s = Base64.Decode(s);

            return s;
        }
    }
}
