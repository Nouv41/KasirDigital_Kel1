#pragma once

#include <QList>
#include <QMainWindow>
#include <QString>

class QButtonGroup;
class QComboBox;
class QDateEdit;
class GrafikBatang;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QSqlQuery;
class QSqlTableModel;
class QStackedWidget;
class QTableView;
class QTableWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void gantiHalaman(int index);

    // Dashboard
    void segarkanDashboard();

    // Kasir
    void tambahItem();
    void hapusItem();
    void batalTransaksi();
    void hitungKembali();
    void simpanTransaksi();

    // Produk
    void tambahProduk();
    void hapusProduk();
    void terapkanFilterProduk();

    // Laporan
    void ubahJenisLaporan();
    void tampilkanLaporan();
    void eksporCsv();
    void simpanPdfLaporan();

private:
    QWidget *buatSidebar();
    QWidget *buatHalamanDashboard();
    QWidget *buatHalamanKasir();
    QWidget *buatHalamanProduk();
    QWidget *buatHalamanLaporan();
    QPushButton *buatTombolAksi(const QString &teks, int jenisIkon);

    void terapkanTema(bool gelap);
    void isiTabel(QTableWidget *tabel, QSqlQuery &q,
                  const QList<int> &kolomRp, const QList<int> &kolomKanan);
    void isiBaris(int row, const QString &kode, const QString &nama,
                  int qty, qlonglong harga);
    void hitungTotal();
    void muatProduk();
    QString formatRp(qlonglong nilai) const;
    qlonglong bacaAngka(const QString &teks) const;
    QString buatTeksStruk(const QString &noStruk, const QString &waktu,
                          qlonglong bayar) const;
    void tampilkanStruk(const QString &teks);

    // Navigasi & tema
    QStackedWidget *halaman = nullptr;
    QButtonGroup *grupNav = nullptr;
    QPushButton *btnTema = nullptr;
    bool m_gelap = true;

    struct IkonAksi {
        QLabel *label = nullptr;
        int jenis = 0;
    };
    QList<IkonAksi> m_ikonAksi;

    // Dashboard
    int periodeAktif = 0; // 0 hari ini, 1 tujuh hari, 2 bulan ini, 3 tahun ini
    QButtonGroup *grupPeriode = nullptr;
    QLabel *lblTglDash = nullptr;
    QLabel *judulPemasukan = nullptr;
    QLabel *judulKeuntungan = nullptr;
    QLabel *judulTransaksi = nullptr;
    QLabel *judulItem = nullptr;
    QLabel *lblDashPemasukan = nullptr;
    QLabel *lblDashKeuntungan = nullptr;
    QLabel *lblDashTransaksi = nullptr;
    QLabel *lblDashItem = nullptr;
    QLabel *lblDashStokAman = nullptr;
    QLabel *lblDashStokMenipis = nullptr;
    QLabel *lblDashStokHabis = nullptr;
    QLabel *lblDashTotalProduk = nullptr;
    QLabel *judulGrafik = nullptr;
    QLabel *judulTerlaris = nullptr;
    QLabel *lblTerlaris[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
    GrafikBatang *grafik = nullptr;
    QTableWidget *tblDashTrx = nullptr;

    // Kasir
    QLineEdit *editKode = nullptr;
    QSpinBox *spinQty = nullptr;
    QTableWidget *tblKeranjang = nullptr;
    QLabel *lblTotal = nullptr;
    QLineEdit *editBayar = nullptr;
    QLabel *lblKembaliJudul = nullptr;
    QLabel *lblKembali = nullptr;
    qlonglong m_total = 0;

    // Produk
    QSqlTableModel *modelProduk = nullptr;
    QTableView *tblProduk = nullptr;
    QLineEdit *editCari = nullptr;
    QComboBox *comboStok = nullptr;
    QLineEdit *editPKode = nullptr;
    QLineEdit *editPNama = nullptr;
    QLineEdit *editPHarga = nullptr;
    QLineEdit *editPModal = nullptr;
    QSpinBox *spinPStok = nullptr;

    // Laporan
    QComboBox *comboJenis = nullptr;
    QDateEdit *dateLaporan = nullptr;
    QTableWidget *tblLaporan = nullptr;
    QLabel *lblLapTrx = nullptr;
    QLabel *lblLapItem = nullptr;
    QLabel *lblLapTotal = nullptr;
    QString m_judulLaporan;
};