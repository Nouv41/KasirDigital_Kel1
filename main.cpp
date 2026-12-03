#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>
#include <QtSql>

// ======================= KONFIGURASI (sesuaikan) =======================
static const QString SERVER   = "localhost\\SQLEXPRESS"; // nama server\instance (samakan dengan SSMS)
static const QString DATABASE = "KasirDigital";          // dibuat otomatis kalau belum ada
static const bool    WINDOWS_AUTH = true;                // false = login pakai user SQL Server
static const QString SQL_USER = "sa";                    // dipakai kalau WINDOWS_AUTH = false
static const QString SQL_PASS = "password_anda";
// ========================================================================

static QString g_driver; // driver ODBC yang berhasil dipakai

static QString connString(const QString &driver, const QString &dbName)
{
    QString s = QString("DRIVER={%1};SERVER=%2;DATABASE=%3;TrustServerCertificate=Yes;")
    .arg(driver, SERVER, dbName);
    if (WINDOWS_AUTH)
        s += "Trusted_Connection=Yes;";
    else
        s += QString("UID=%1;PWD=%2;").arg(SQL_USER, SQL_PASS);
    return s;
}

// Coba beberapa nama driver ODBC SQL Server sampai ada yang berhasil
static bool bukaKoneksi(QSqlDatabase &db, const QString &dbName, QString &err)
{
    const QStringList drivers = {"ODBC Driver 18 for SQL Server",
                                 "ODBC Driver 17 for SQL Server",
                                 "SQL Server"};
    err.clear();
    for (const QString &d : drivers) {
        db.setDatabaseName(connString(d, dbName));
        if (db.open()) {
            g_driver = d;
            return true;
        }
        err += d + ":\n  " + db.lastError().text() + "\n";
    }
    return false;
}

static bool jalankan(const QString &sql, QString &err)
{
    QSqlQuery q;
    if (!q.exec(sql)) {
        err = q.lastError().text();
        return false;
    }
    return true;
}

static bool initDatabase(QString &err)
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");

    // 1) Konek ke master, buat database kalau belum ada
    if (!bukaKoneksi(db, "master", err))
        return false;
    if (!jalankan(QString("IF DB_ID('%1') IS NULL CREATE DATABASE [%1]").arg(DATABASE), err))
        return false;
    db.close();

    // 2) Konek ke database kasir
    db.setDatabaseName(connString(g_driver, DATABASE));
    if (!db.open()) {
        err = db.lastError().text();
        return false;
    }

    // 3) Buat tabel kalau belum ada
    if (!jalankan(
            "IF OBJECT_ID('dbo.produk','U') IS NULL "
            "CREATE TABLE dbo.produk ("
            "id INT IDENTITY(1,1) PRIMARY KEY,"
            "kode NVARCHAR(50) NOT NULL UNIQUE,"
            "nama NVARCHAR(200) NOT NULL,"
            "harga BIGINT NOT NULL,"
            "stok INT NOT NULL,"
            "harga_beli BIGINT NOT NULL DEFAULT 0)", err))
        return false;

    if (!jalankan(
            "IF OBJECT_ID('dbo.transaksi','U') IS NULL "
            "CREATE TABLE dbo.transaksi ("
            "id INT IDENTITY(1,1) PRIMARY KEY,"
            "waktu DATETIME2 NOT NULL,"
            "total BIGINT NOT NULL,"
            "bayar BIGINT NOT NULL)", err))
        return false;

    if (!jalankan(
            "IF OBJECT_ID('dbo.detail','U') IS NULL "
            "CREATE TABLE dbo.detail ("
            "id INT IDENTITY(1,1) PRIMARY KEY,"
            "transaksi_id INT NOT NULL REFERENCES dbo.transaksi(id),"
            "produk_id INT NOT NULL REFERENCES dbo.produk(id),"
            "qty INT NOT NULL,"
            "subtotal BIGINT NOT NULL,"
            "hpp BIGINT NOT NULL DEFAULT 0)", err))
        return false;

    // 3b) Migrasi: database lama (versi sebelumnya) ditambah kolom baru otomatis
    //     harga_beli = harga modal produk, hpp = harga modal saat transaksi terjadi
    if (!jalankan(
            "IF COL_LENGTH('dbo.produk','harga_beli') IS NULL "
            "ALTER TABLE dbo.produk ADD harga_beli BIGINT NOT NULL "
            "CONSTRAINT DF_produk_harga_beli DEFAULT 0", err))
        return false;
    if (!jalankan(
            "IF COL_LENGTH('dbo.detail','hpp') IS NULL "
            "ALTER TABLE dbo.detail ADD hpp BIGINT NOT NULL "
            "CONSTRAINT DF_detail_hpp DEFAULT 0", err))
        return false;

    // 4) Data contoh kalau produk masih kosong
    int jumlahProduk = 0;
    {
        QSqlQuery q;
        if (q.exec("SELECT COUNT(*) FROM dbo.produk") && q.next())
            jumlahProduk = q.value(0).toInt();
        q.finish();
    }
    if (jumlahProduk == 0) {
        if (!jalankan(
                "INSERT INTO dbo.produk(kode,nama,harga,stok,harga_beli) VALUES"
                "('P001',N'Indomie Goreng',3500,100,2800),"
                "('P002',N'Aqua 600ml',4000,80,3000),"
                "('P003',N'Teh Botol',5000,50,3800),"
                "('P004',N'Kopi Sachet',2000,200,1500),"
                "('P005',N'Roti Tawar',16000,20,13000),"
                "('P006',N'Buku Tulis 38 Lembar',5000,60,3500),"
                "('P007',N'Pulpen Standard',3000,8,2000),"
                "('P008',N'Penghapus',2000,0,1200)", err))
            return false;
    }
    return true;
}

// ----------------------------------------------------------------------
// Katalog produk tambahan.
// Acuan harga: "harga normal" di katalog promo Indomaret 2026 (untuk paket
// seperti 5 pcs atau 2 pcs, harganya dibagi jumlah isi). Harga bisa berbeda
// tiap toko dan daerah, silakan sesuaikan di menu Produk.
//
// Diimpor SEKALI saja. Produk yang kode atau namanya sudah ada tidak ditimpa.
// Harga beli diisi perkiraan (RASIO_MODAL x harga jual), silakan sesuaikan.
// ----------------------------------------------------------------------
struct ProdukKatalog
{
    const char *kode;
    const char *nama;
    int harga;
    int stok;
};

static const ProdukKatalog KATALOG[] = {
    {"MI001", "Indomie Goreng Rendang", 3200, 40},
    {"MI002", "Indomie Goreng Aceh", 3200, 40},
    {"MI003", "Indomie Goreng Ayam Geprek", 3200, 40},
    {"MI004", "Indomie Goreng Cabe Ijo", 3200, 40},
    {"MI005", "Indomie Goreng Kriuk Pedas", 3200, 40},
    {"MI006", "Indomie Goreng Rica-Rica", 3200, 40},
    {"MI007", "Indomie Goreng Jumbo Spesial", 4200, 40},
    {"MI008", "Indomie Goreng Jumbo Ayam Panggang", 4200, 40},
    {"MI009", "Indomie Kuah Ayam Bawang", 3200, 40},
    {"MI010", "Indomie Kuah Soto Mie", 3200, 40},
    {"MI011", "Indomie Kuah Kaldu Ayam", 3200, 40},
    {"MI012", "Indomie Kuah Soto Spesial", 3200, 40},
    {"MI013", "Indomie Kuah Kari Ayam", 3200, 40},
    {"MI014", "Mie Sedaap Goreng", 3200, 40},
    {"MI015", "Mie Sedaap Ayam Bawang", 3000, 40},
    {"MI016", "Mie Sedaap Soto", 3000, 40},
    {"MI017", "Mie Sedaap Kari Spesial", 3000, 40},
    {"MI018", "Pop Mie Ayam 75g", 5700, 40},
    {"MI019", "Pop Mie Baso 75g", 5700, 40},
    {"MI020", "Pop Mie Kari Ayam 75g", 5700, 40},
    {"MI021", "Pop Mie Soto Ayam 75g", 5700, 40},
    {"MI022", "Pop Mie Ayam Bawang 75g", 5700, 40},
    {"MI023", "Pop Mie Indomie Goreng Cup 80g", 5700, 40},
    {"MI024", "Sedaap Cup Soto", 5600, 40},
    {"MI025", "Gaga Mie Cup Soto 75g", 6600, 40},
    {"MI026", "Mi Gelas Ayam Bawang Isi 6", 7500, 30},
    {"MI027", "Sedaap Tasty Bakmi Ayam 129g", 6000, 40},
    {"MI028", "Bihunku Bihun Goreng Spesial", 4000, 40},
    {"MI029", "Wow Spageti Carbonara", 3500, 40},
    {"MI030", "Samyang Mie Goreng Pedas Ayam Carbonara 130g", 26500, 12},
    {"MI031", "Kanzler Sosis Singles Keju 60g", 8900, 30},
    {"MN001", "Aqua 1500ml", 6600, 30},
    {"MN002", "Le Minerale 600ml", 3600, 30},
    {"MN003", "Le Minerale 1500ml", 6500, 30},
    {"MN004", "Le Minerale 330ml Dus Isi 6", 14900, 12},
    {"MN005", "Indomaret Air Mineral 1L", 4000, 30},
    {"MN006", "Crystalin Air Mineral 600ml", 3300, 30},
    {"MN007", "Crystalin Air Mineral 1500ml", 6100, 30},
    {"MN008", "Pucuk Harum Less Sugar 350ml", 3800, 30},
    {"MN009", "Pucuk Harum Teh 500ml", 7600, 30},
    {"MN010", "Pucuk Harum Teh Melati 1.3L", 12800, 30},
    {"MN011", "Pucuk Harum Teh Melati 300ml Kotak", 4300, 30},
    {"MN012", "Teh Gelas Teh Melati 350ml", 3400, 30},
    {"MN013", "S-Tee Teh Melati 350ml", 3400, 30},
    {"MN014", "Ichi Ocha Teh Melati 350ml", 3700, 30},
    {"MN015", "Teh Lemon Madu 350ml", 3400, 30},
    {"MN016", "Aje Big Nipis Madu 350ml", 3500, 30},
    {"MN017", "Pocari Sweat 900ml", 13600, 30},
    {"MN018", "Pocari Sweat 2L", 23500, 12},
    {"MN019", "Mizone Activ 500ml", 6500, 30},
    {"MN020", "Isoplus 350ml", 3500, 30},
    {"MN021", "Ewater Isotonik 555ml", 6000, 30},
    {"MN022", "Ewater Isotonik 380ml", 4600, 30},
    {"MN023", "You C1000 Isotonic 500ml", 8700, 30},
    {"MN024", "Indomaret Minuman Isotonik 350ml", 5500, 30},
    {"MN025", "Frisian Flag UHT Cokelat 225ml", 6500, 30},
    {"MN026", "Oatside Oat Chocolate 200ml", 8900, 30},
    {"MN027", "Cap Panda Grass Jelly 310ml", 8000, 30},
    {"MN028", "Cap Badak Larutan Penyegar 500ml", 9500, 30},
    {"MN029", "Kratingdaeng 150ml", 6500, 30},
    {"MN030", "Extra Joss Ultimate 250ml", 8900, 30},
    {"MN031", "Regen Minuman Vitamin 300ml", 7500, 30},
    {"MN032", "Indomilk Kental Manis Putih 545g", 17900, 12},
    {"SN001", "Chitato Sapi Panggang 68g", 11900, 30},
    {"SN002", "Chitato Lite Nori Seaweed 65g", 11900, 30},
    {"SN003", "Chitato Mi Goreng 115g", 17500, 12},
    {"SN004", "Chitato Sapi Panggang 120g", 17500, 12},
    {"SN005", "Taro Net Seaweed 62g", 9900, 30},
    {"SN006", "Taro Net Potato Barbeque 62g", 9900, 30},
    {"SN007", "Taro Net Seaweed 32g", 5700, 30},
    {"SN008", "Taro Net Seaweed 115g", 17200, 12},
    {"SN009", "Potabee Beef BBQ 115g", 15900, 12},
    {"SN010", "Qtela Keripik Singkong 175g", 17900, 12},
    {"SN011", "Pringles Potato Crisps 102g", 28400, 12},
    {"SN012", "Dua Kelinci Pilus Tic Tac 80g", 7300, 30},
    {"SN013", "Dua Kelinci Kacang Sangrai 180g", 21500, 12},
    {"SN014", "Rebo Kuaci 120g", 17200, 12},
    {"SN015", "Floaty Snack Terserah 60g", 9900, 30},
    {"SN016", "Oreo Sandwich Original 105g", 9900, 30},
    {"SN017", "Oreo Sandwich Mini 58g", 9900, 30},
    {"SN018", "Oreo Soft Cake Multipack 96g", 18900, 12},
    {"SN019", "Tango Wafer Chocolate 100g", 8600, 30},
    {"SN020", "Tango Waffle Wa.hh Chocolate 67g", 8500, 30},
    {"SN021", "Beng-Beng Maxx 32g", 6700, 30},
    {"SN022", "Beng-Beng Share It Isi 10", 16000, 12},
    {"SN023", "Beng-Beng Nuts Almond 35g", 10700, 30},
    {"SN024", "Silverqueen Almond 52g", 16300, 12},
    {"SN025", "Silverqueen Cashew 52g", 16300, 12},
    {"SN026", "Meiji Hello Panda Cokelat 42g", 9000, 30},
    {"SN027", "Biskuat Bites Cokelat 35g", 6500, 30},
    {"SN028", "Good Time Chocochips Classic 72g", 9900, 30},
    {"SN029", "Roma Biskuit Kelapa 6x23g", 9500, 30},
    {"SN030", "Roma Wafello Italian Choco Blast 97g", 9500, 30},
    {"SN031", "Happydent Cool Mint 28g", 8900, 30},
    {"SN032", "Indomaret Gummy Choco Mix Fruits 40g", 10500, 30},
    {"LN001", "Kewpie Mayones Original 70g", 9900, 30},
    {"LN002", "Indomaret Abon Ayam 80g", 13500, 30},
    {"LN003", "Formula Sikat Gigi Genio Soft Isi 3", 8200, 30},
    };

static const double RASIO_MODAL = 0.88;
static const QString KUNCI_KATALOG = "katalog_indomaret_v1";

static bool importKatalog(QString &err)
{
    if (!jalankan(
            "IF OBJECT_ID('dbo.info_sistem','U') IS NULL "
            "CREATE TABLE dbo.info_sistem ("
            "kunci NVARCHAR(50) NOT NULL PRIMARY KEY,"
            "nilai NVARCHAR(200) NOT NULL)", err))
        return false;

    // Sudah pernah diimpor? Kalau ya, lewati supaya produk yang dihapus tidak muncul lagi.
    bool sudah = false;
    {
        QSqlQuery q;
        q.prepare("SELECT COUNT(*) FROM dbo.info_sistem WHERE kunci = ?");
        q.addBindValue(KUNCI_KATALOG);
        sudah = q.exec() && q.next() && q.value(0).toInt() > 0;
        q.finish();
    }
    if (sudah)
        return true;

    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();

    for (const ProdukKatalog &p : KATALOG) {
        const QString kode = QString::fromUtf8(p.kode);
        const QString nama = QString::fromUtf8(p.nama);

        bool ada = false;
        {
            QSqlQuery cek;
            cek.prepare("SELECT COUNT(*) FROM dbo.produk WHERE kode = ? OR nama = ?");
            cek.addBindValue(kode);
            cek.addBindValue(nama);
            ada = cek.exec() && cek.next() && cek.value(0).toInt() > 0;
            cek.finish();
        }
        if (ada)
            continue;

        const qlonglong modal = qlonglong(qRound(p.harga * RASIO_MODAL / 100.0)) * 100;

        QSqlQuery ins;
        ins.prepare("INSERT INTO dbo.produk(kode,nama,harga,stok,harga_beli) VALUES(?,?,?,?,?)");
        ins.addBindValue(kode);
        ins.addBindValue(nama);
        ins.addBindValue(p.harga);
        ins.addBindValue(p.stok);
        ins.addBindValue(modal);
        if (!ins.exec()) {
            err = kode + ": " + ins.lastError().text();
            ins.finish();
            db.rollback();
            return false;
        }
        ins.finish();
    }

    QSqlQuery tandai;
    tandai.prepare("INSERT INTO dbo.info_sistem(kunci,nilai) VALUES(?,?)");
    tandai.addBindValue(KUNCI_KATALOG);
    tandai.addBindValue(QDate::currentDate().toString("yyyy-MM-dd"));
    if (!tandai.exec()) {
        err = tandai.lastError().text();
        tandai.finish();
        db.rollback();
        return false;
    }
    tandai.finish();

    db.commit();
    return true;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setStyle("Fusion"); // tampilan konsisten di semua versi Windows
    a.setApplicationName("Kasir Digital Kel.1");

    QString err;
    if (!initDatabase(err)) {
        QMessageBox::critical(nullptr, "Gagal konek ke SQL Server",
                              "Pastikan SQL Server berjalan, nama server benar, "
                              "dan ODBC Driver for SQL Server sudah terpasang.\n\n"
                              "Detail error:\n" + err);
        return -1;
    }

    // Tambahkan katalog produk (hanya sekali). Kalau gagal, aplikasi tetap jalan.
    if (!importKatalog(err)) {
        QMessageBox::warning(nullptr, "Produk tambahan",
                             "Daftar produk tambahan gagal dimuat, aplikasi tetap berjalan.\n\n"
                             "Detail error:\n" + err);
    }

    MainWindow w;
    w.show();
    return a.exec();
}