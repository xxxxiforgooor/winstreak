using LiteDB;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace server
{
    public static class Database
    {
        private static readonly string _databasePath = "licenses.db";
        private static readonly object _lockObject = new object();

        static Database()
        {
            EnsureDatabaseExists();
        }

        private static void EnsureDatabaseExists()
        {
            if (!File.Exists(_databasePath))
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    col.EnsureIndex(x => x.key);
                }
            }
        }

        public static License GetLicenseByKey(string key)
        {
            lock (_lockObject)
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    return col.FindOne(x => x.key == key);
                }
            }
        }

        public static List<License> GetAllLicenses()
        {
            lock (_lockObject)
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    return col.FindAll().ToList();
                }
            }
        }

        public static bool InsertLicense(License license)
        {
            lock (_lockObject)
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    
                    if (col.FindOne(x => x.key == license.key) != null)
                        return false;

                    col.Insert(license);
                    return true;
                }
            }
        }

        public static bool UpdateLicense(License license)
        {
            lock (_lockObject)
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    return col.Update(license);
                }
            }
        }

        public static bool DeleteLicense(string key)
        {
            lock (_lockObject)
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    return col.DeleteMany(x => x.key == key) > 0;
                }
            }
        }

        public static bool UpsertLicense(License license)
        {
            lock (_lockObject)
            {
                using (var db = new LiteDatabase(_databasePath))
                {
                    var col = db.GetCollection<License>("licenses");
                    return col.Upsert(license);
                }
            }
        }
    }
}
