#include "mainwindow.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMouseEvent>
#include <QScrollArea>
#include <QSettings>
#include <QTime>
#include <QToolTip>
#include <QtMath>
#include <QMap>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPaintEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStringConverter>
#include <QStyle>
#include <QTableView>
#include <QTableWidget>
#include <QTextDocument>
#include <QTextStream>
#include <QVBoxLayout>
#include <QtSql>

// ======================= KONFIGURASI (sesuaikan) =======================
static const QString NAMA_TOKO   = "Kasir Digital Kel.1";
static const QString ALAMAT_TOKO = "Jl. Abdul Muis No. 44, Petojo Selatan, Gambir, Jakarta Pusat, DKI Jakarta 10160";
static const QString TELP_TOKO   = "Telp. (021) 3843975";
static const QString NAMA_KASIR  = "Kasir Digital Kel.1";
static const int     LEBAR_STRUK = 32; // 32 = kertas 58mm, 42 = kertas 80mm
static const int     BATAS_STOK  = 10; // stok <= angka ini dianggap menipis
// ========================================================================

static const QString GAYA_KEMBALI_OK    = "font-size: 20pt; font-weight: bold; color: #16a34a;";
static const QString GAYA_KEMBALI_KURANG = "font-size: 20pt; font-weight: bold; color: #dc2626;";

// Gaya khusus jendela struk (sengaja tetap terang, tidak ikut mode gelap)
static const char *STYLE_STRUK = R"(
QWidget { background: #ffffff; color: #1f2937; font-family: "Segoe UI", Arial, sans-serif; font-size: 10pt; }
QLabel { background: transparent; }
QFrame#sidebar { background: #ffffff; border-right: 1px solid #e5e7eb; }
QLabel#brand { font-size: 17pt; font-weight: bold; color: #1565c0; }
QLabel#brandSub { color: #6b7280; font-size: 9pt; }
QPushButton#nav { text-align: left; padding: 11px 16px; border: none; border-radius: 8px; background: transparent; color: #374151; font-size: 11pt; }
QPushButton#nav:hover { background: #f3f4f6; }
QPushButton#nav:checked { background: #e3f0ff; color: #1565c0; font-weight: bold; }
QLabel#judul { font-size: 20pt; font-weight: bold; color: #111827; }
QLabel#tanggal { color: #6b7280; }
QLabel#bagian { font-size: 12pt; font-weight: bold; color: #111827; }
QLabel#cardJudul { color: #6b7280; font-size: 9pt; }
QFrame#card { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 12px; }
QFrame#panel { background: #f8fbff; border: 1px solid #dbeafe; border-radius: 12px; }
QLineEdit, QSpinBox, QComboBox, QDateEdit { background: #ffffff; border: 1px solid #d1d5db; border-radius: 6px; padding: 6px 8px; min-height: 22px; }
QLineEdit:focus, QSpinBox:focus, QComboBox:focus, QDateEdit:focus { border: 1px solid #1976d2; }
QAbstractSpinBox QLineEdit { border: none; padding: 0; background: transparent; min-height: 0; }
QPushButton { background: #ffffff; border: 1px solid #d1d5db; border-radius: 6px; padding: 7px 14px; }
QPushButton:hover { background: #f3f4f6; }
QPushButton#utama { background: #1976d2; color: #ffffff; border: none; font-weight: bold; }
QPushButton#utama:hover { background: #1565c0; }
QPushButton#bahaya { color: #b91c1c; border: 1px solid #fecaca; }
QPushButton#bahaya:hover { background: #fef2f2; }
QTableView, QTableWidget { background: #ffffff; border: 1px solid #e5e7eb; alternate-background-color: #f8fbff; selection-background-color: #dbeafe; selection-color: #111827; }
QHeaderView::section { background: #1976d2; color: #ffffff; padding: 8px; border: none; font-weight: bold; }
QPlainTextEdit { background: #ffffff; border: 1px solid #e5e7eb; }
QComboBox QAbstractItemView { background: #ffffff; selection-background-color: #dbeafe; selection-color: #111827; }
QMessageBox { background: #ffffff; }
)";

// ----------------------------------------------------- Tema terang / gelap
// Setiap warna diberi nama (@NAMA@), lalu diganti sesuai mode yang dipilih.
struct WarnaTema
{
    const char *kunci;
    const char *gelap;
    const char *terang;
};

static const WarnaTema PALET_TEMA[] = {
    {"@BG@",            "#121212", "#ffffff"},
    {"@SURFACE@",       "#1a1a1a", "#ffffff"},
    {"@SURFACE2@",      "#202020", "#f8fafc"},
    {"@BORDER@",        "#2c2c2c", "#e5e7eb"},
    {"@TEXT@",          "#f3f4f6", "#111827"},
    {"@TEXT2@",         "#d1d5db", "#374151"},
    {"@MUTED@",         "#9ca3af", "#6b7280"},
    {"@ACCENT@",        "#2563eb", "#1976d2"},
    {"@ACCENT_HOVER@",  "#1d4ed8", "#1565c0"},
    {"@ACCENT_TEXT@",   "#60a5fa", "#1565c0"},
    {"@INPUT@",         "#1a1a1a", "#ffffff"},
    {"@INPUT_BORDER@",  "#3a3a3a", "#d1d5db"},
    {"@BTN@",           "#232323", "#ffffff"},
    {"@HOVER@",         "#2a2a2a", "#f3f4f6"},
    {"@NAV_BG@",        "#1e2f4d", "#e3f0ff"},
    {"@HEAD_BG@",       "#262626", "#1976d2"},
    {"@HEAD_TEXT@",     "#e5e7eb", "#ffffff"},
    {"@ALT@",           "#1e1e1e", "#f8fbff"},
    {"@SEL@",           "#1e3a5f", "#dbeafe"},
    {"@DANGER@",        "#f87171", "#b91c1c"},
    {"@DANGER_BORDER@", "#7f1d1d", "#fecaca"},
    {"@DANGER_HOVER@",  "#2a1515", "#fef2f2"},
    {"@SCROLL@",        "#4b5563", "#cbd5e1"},
    };

static const char *TEMPLATE_TEMA = R"CSS(
QWidget { background: @BG@; color: @TEXT@; font-family: "Segoe UI", Arial, sans-serif; font-size: 10pt; }
QLabel { background: transparent; }
QScrollArea { border: none; background: transparent; }
QFrame#sidebar { background: @SURFACE@; border-right: 1px solid @BORDER@; }
QLabel#brand { font-size: 17pt; font-weight: bold; color: @ACCENT_TEXT@; }
QLabel#brandSub { color: @MUTED@; font-size: 9pt; }
QPushButton#nav { text-align: left; padding: 11px 16px; border: none; border-radius: 8px; background: transparent; color: @TEXT2@; font-size: 11pt; }
QPushButton#nav:hover { background: @HOVER@; }
QPushButton#nav:checked { background: @NAV_BG@; color: @ACCENT_TEXT@; font-weight: bold; }
QPushButton#tema { text-align: left; padding: 9px 14px; border: 1px solid @BORDER@; border-radius: 8px; background: transparent; color: @TEXT2@; }
QPushButton#tema:hover { background: @HOVER@; }
QLabel#judul { font-size: 20pt; font-weight: bold; color: @TEXT@; }
QLabel#tanggal { color: @MUTED@; }
QLabel#bagian { font-size: 12pt; font-weight: bold; color: @TEXT@; }
QLabel#cardJudul { color: @MUTED@; font-size: 9pt; }
QLabel#rankTeks { color: @TEXT2@; font-size: 10pt; }
QFrame#card { background: @SURFACE@; border: 1px solid @BORDER@; border-radius: 12px; }
QFrame#panel { background: @SURFACE2@; border: 1px solid @BORDER@; border-radius: 12px; }
QLineEdit, QSpinBox, QComboBox, QDateEdit { background: @INPUT@; border: 1px solid @INPUT_BORDER@; border-radius: 6px; padding: 6px 8px; min-height: 22px; }
QLineEdit:focus, QSpinBox:focus, QComboBox:focus, QDateEdit:focus { border: 1px solid @ACCENT@; }
QAbstractSpinBox QLineEdit { border: none; padding: 0; background: transparent; min-height: 0; }
QPushButton { background: @BTN@; border: 1px solid @INPUT_BORDER@; border-radius: 6px; padding: 7px 14px; }
QPushButton:hover { background: @HOVER@; }
QPushButton#utama { background: @ACCENT@; color: #ffffff; border: none; font-weight: bold; }
QPushButton#utama:hover { background: @ACCENT_HOVER@; }
QPushButton#bahaya { color: @DANGER@; border: 1px solid @DANGER_BORDER@; }
QPushButton#bahaya:hover { background: @DANGER_HOVER@; }
QPushButton#aksi { background: @SURFACE2@; border: 1px solid @BORDER@; border-radius: 10px; padding: 0; }
QPushButton#aksi:hover { background: @HOVER@; border: 1px solid @ACCENT@; }
QPushButton#periode { padding: 6px 14px; border: 1px solid @INPUT_BORDER@; border-radius: 14px; background: transparent; color: @TEXT2@; }
QPushButton#periode:hover { background: @HOVER@; }
QPushButton#periode:checked { background: @ACCENT@; color: #ffffff; border: 1px solid @ACCENT@; font-weight: bold; }
QTableView, QTableWidget { background: @SURFACE@; border: 1px solid @BORDER@; alternate-background-color: @ALT@; selection-background-color: @SEL@; selection-color: @TEXT@; }
QHeaderView::section { background: @HEAD_BG@; color: @HEAD_TEXT@; padding: 8px; border: none; font-weight: bold; }
QPlainTextEdit { background: @SURFACE@; border: 1px solid @BORDER@; }
QComboBox QAbstractItemView { background: @SURFACE@; color: @TEXT@; selection-background-color: @SEL@; selection-color: @TEXT@; }
QMessageBox { background: @BG@; }
QToolTip { background: @SURFACE2@; color: @TEXT@; border: 1px solid @BORDER@; padding: 4px; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: @SCROLL@; border-radius: 5px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:horizontal { background: @SCROLL@; border-radius: 5px; min-width: 30px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }
)CSS";

static QString buatTema(bool gelap)
{
    QString css = QString::fromUtf8(TEMPLATE_TEMA);
    for (const WarnaTema &w : PALET_TEMA)
        css.replace(QString::fromUtf8(w.kunci), QString::fromUtf8(gelap ? w.gelap : w.terang));
    return css;
}


// ------------------------------------------------------------- Helper umum

// 1234567 -> "1.234.567"
static QString angka(qlonglong n)
{
    QString s = QString::number(qAbs(n));
    for (int i = int(s.length()) - 3; i > 0; i -= 3)
        s.insert(i, '.');
    return n < 0 ? "-" + s : s;
}

static QString tengah(const QString &t, int w)
{
    return QString(qMax(0, (w - int(t.length())) / 2), ' ') + t;
}

static QString kiriKanan(const QString &kiri, const QString &kanan, int w)
{
    return kiri + QString(qMax(1, w - int(kiri.length()) - int(kanan.length())), ' ') + kanan;
}

// Pecah teks panjang jadi beberapa baris sesuai lebar struk
static QStringList bungkus(const QString &teks, int w)
{
    QStringList hasil;
    QString baris;
    const QStringList kata = teks.split(' ', Qt::SkipEmptyParts);
    for (const QString &k : kata) {
        if (!baris.isEmpty() && int(baris.length()) + 1 + int(k.length()) > w) {
            hasil << baris;
            baris = k;
        } else {
            if (!baris.isEmpty())
                baris += ' ';
            baris += k;
        }
    }
    if (!baris.isEmpty())
        hasil << baris;
    return hasil;
}

static void cetakKePrinter(QPrinter &printer, const QString &teks, const QFont &font)
{
    QTextDocument doc;
    doc.setDefaultFont(font);
    doc.setPlainText(teks);
    doc.print(&printer);
}

// Ambil satu nilai (kolom pertama baris pertama) dari query
static QVariant nilaiTunggal(const QString &sql, const QVariantList &param = {})
{
    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &p : param)
        q.addBindValue(p);
    QVariant hasil;
    if (q.exec() && q.next())
        hasil = q.value(0);
    q.finish();
    return hasil;
}


// 1500000 -> "1,5jt", 25000 -> "25rb"
static QString singkatRp(qlonglong v)
{
    if (v >= 1000000)
        return QString::number(v / 1000000.0, 'f', 1) + "jt";
    if (v >= 1000)
        return QString::number(v / 1000) + "rb";
    return QString::number(v);
}

// Ikon sederhana untuk tombol aksi cepat (digambar manual, tanpa file gambar)
static QPixmap gambarIkon(int jenis, const QColor &warna)
{
    const int ukuran = 28;
    const qreal dpr = 2.0;
    QPixmap pm(int(ukuran * dpr), int(ukuran * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(warna, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    switch (jenis) {
    case 0: // lingkaran dengan tanda plus (transaksi baru)
        p.drawEllipse(QRectF(4, 4, 20, 20));
        p.drawLine(QPointF(14, 9), QPointF(14, 19));
        p.drawLine(QPointF(9, 14), QPointF(19, 14));
        break;
    case 1: // kotak dengan plus kecil (tambah produk)
        p.drawRoundedRect(QRectF(4, 9, 17, 15), 2, 2);
        p.drawLine(QPointF(4, 14), QPointF(21, 14));
        p.drawLine(QPointF(12.5, 14), QPointF(12.5, 24));
        p.drawLine(QPointF(23, 3), QPointF(23, 9));
        p.drawLine(QPointF(20, 6), QPointF(26, 6));
        break;
    default: // dokumen (laporan)
        p.drawRoundedRect(QRectF(6, 3, 16, 22), 3, 3);
        p.drawLine(QPointF(10, 10), QPointF(18, 10));
        p.drawLine(QPointF(10, 14), QPointF(18, 14));
        p.drawLine(QPointF(10, 18), QPointF(15, 18));
        break;
    }
    return pm;
}

// Grafik batang sederhana (digambar manual, tanpa modul Qt Charts).
// Mendukung mode terang/gelap, tooltip saat kursor di atas batang,
// dan label sumbu yang otomatis dijarangkan kalau batangnya banyak.
class GrafikBatang : public QWidget
{
public:
    explicit GrafikBatang(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(190);
        setMouseTracking(true);
    }

    void setTema(bool gelap)
    {
        m_gelap = gelap;
        update();
    }

    void setSorot(int indeks)
    {
        m_sorot = indeks;
        update();
    }

    void setData(const QStringList &label, const QList<qlonglong> &nilai, const QStringList &tip)
    {
        m_label = label;
        m_nilai = nilai;
        m_tip = tip;
        m_hover = -1;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const QColor warnaMuted(m_gelap ? "#9ca3af" : "#6b7280");
        const QColor warnaTeks(m_gelap ? "#d1d5db" : "#374151");
        const QColor warnaGaris(m_gelap ? "#2e2e2e" : "#e5e7eb");
        const QColor warnaBatang(m_gelap ? "#8ab4f0" : "#bfdbfe");
        const QColor warnaHover(m_gelap ? "#b5d0f7" : "#93c5fd");
        const QColor warnaSorot(m_gelap ? "#3b82f6" : "#1976d2");

        const int n = int(m_nilai.size());
        const QRectF area(6, 22, width() - 12, height() - 22 - 24);

        p.setPen(warnaGaris);
        p.drawLine(QPointF(area.left(), area.bottom()), QPointF(area.right(), area.bottom()));
        if (n == 0)
            return;

        QFont f = font();
        f.setPointSize(8);
        p.setFont(f);

        qlonglong maks = 0;
        for (qlonglong v : m_nilai)
            maks = qMax(maks, v);
        if (maks == 0) {
            p.setPen(warnaMuted);
            p.drawText(area, Qt::AlignCenter, QString("Belum ada pemasukan pada periode ini"));
        }

        const qreal slot = area.width() / n;
        const qreal lebar = qMin<qreal>(slot * 0.6, 56);
        const int langkah = qMax(1, qCeil(44.0 / slot)); // jarangkan label sumbu
        const bool tampilNilai = slot >= 48;

        for (int i = 0; i < n; ++i) {
            const qlonglong v = m_nilai[i];
            if (v > 0 && maks > 0) {
                const qreal tinggi = qMax<qreal>(area.height() * qreal(v) / qreal(maks), 4);
                const qreal x = area.left() + i * slot + (slot - lebar) / 2;
                const QRectF batang(x, area.bottom() - tinggi, lebar, tinggi);

                p.setPen(Qt::NoPen);
                p.setBrush(i == m_sorot ? warnaSorot : (i == m_hover ? warnaHover : warnaBatang));
                p.drawRoundedRect(batang, 4, 4);

                if (tampilNilai) {
                    p.setPen(warnaTeks);
                    p.drawText(QRectF(area.left() + i * slot, batang.top() - 18, slot, 16),
                               Qt::AlignCenter, singkatRp(v));
                }
            }

            if (i % langkah == 0) {
                const qreal lebarLabel = slot * langkah;
                p.setPen(i == m_sorot ? warnaSorot : warnaMuted);
                p.drawText(QRectF(area.left() + (i + 0.5) * slot - lebarLabel / 2,
                                  area.bottom() + 6, lebarLabel, 16),
                           Qt::AlignCenter, m_label.value(i));
            }
        }
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        const int n = int(m_nilai.size());
        int idx = -1;
        if (n > 0) {
            const qreal slot = (width() - 12.0) / n;
            const int i = qFloor((e->position().x() - 6) / slot);
            if (i >= 0 && i < n)
                idx = i;
        }
        if (idx != m_hover) {
            m_hover = idx;
            update();
            if (idx >= 0)
                QToolTip::showText(e->globalPosition().toPoint(), m_tip.value(idx), this);
            else
                QToolTip::hideText();
        }
    }

    void leaveEvent(QEvent *) override
    {
        m_hover = -1;
        update();
        QToolTip::hideText();
    }

private:
    QStringList m_label;
    QList<qlonglong> m_nilai;
    QStringList m_tip;
    bool m_gelap = true;
    int m_sorot = -1;
    int m_hover = -1;
};

// Isi grafik sesuai periode: 0 = per jam, 1 dan 2 = per hari, 3 = per bulan
static void isiGrafik(GrafikBatang *g, int periode, const QDate &hariIni,
                      const QDate &mulai, const QDate &akhir)
{
    const QLocale lokal(QLocale::Indonesian);
    QMap<QString, qlonglong> data;

    {
        QSqlQuery q;
        if (periode == 0) {
            q.prepare("SELECT DATEPART(HOUR, waktu), SUM(total) FROM transaksi "
                      "WHERE waktu >= CAST(? AS DATE) AND waktu < CAST(? AS DATE) "
                      "GROUP BY DATEPART(HOUR, waktu)");
        } else if (periode == 3) {
            q.prepare("SELECT MONTH(waktu), SUM(total) FROM transaksi "
                      "WHERE waktu >= CAST(? AS DATE) AND waktu < CAST(? AS DATE) "
                      "GROUP BY MONTH(waktu)");
        } else {
            q.prepare("SELECT CONVERT(VARCHAR(10), x.tgl, 23), SUM(x.total) FROM "
                      "(SELECT CAST(waktu AS DATE) AS tgl, total FROM transaksi "
                      "WHERE waktu >= CAST(? AS DATE) AND waktu < CAST(? AS DATE)) x "
                      "GROUP BY x.tgl");
        }
        q.addBindValue(mulai.toString("yyyy-MM-dd"));
        q.addBindValue(akhir.toString("yyyy-MM-dd"));
        if (q.exec())
            while (q.next())
                data[q.value(0).toString()] = q.value(1).toLongLong();
        q.finish();
    }

    QStringList label, tip;
    QList<qlonglong> nilai;
    int sorot = -1;

    if (periode == 0) {
        for (int j = 0; j < 24; ++j) {
            const QString jam = QString("%1").arg(j, 2, 10, QChar('0'));
            const qlonglong v = data.value(QString::number(j), 0);
            label << jam;
            nilai << v;
            tip << QString("%1.00 - %1.59: Rp %2").arg(jam).arg(angka(v));
        }
        sorot = QTime::currentTime().hour();
    } else if (periode == 3) {
        for (int m = 1; m <= 12; ++m) {
            const QDate d(mulai.year(), m, 1);
            const qlonglong v = data.value(QString::number(m), 0);
            label << lokal.toString(d, QStringLiteral("MMM"));
            nilai << v;
            tip << lokal.toString(d, QStringLiteral("MMMM yyyy")) + ": Rp " + angka(v);
        }
        sorot = hariIni.month() - 1;
    } else {
        for (QDate d = mulai; d < akhir; d = d.addDays(1)) {
            const qlonglong v = data.value(d.toString("yyyy-MM-dd"), 0);
            label << (periode == 1 ? lokal.toString(d, QStringLiteral("ddd d"))
                                   : QString::number(d.day()));
            nilai << v;
            tip << lokal.toString(d, QStringLiteral("dddd, d MMMM yyyy")) + ": Rp " + angka(v);
            if (d == hariIni)
                sorot = int(nilai.size()) - 1;
        }
    }

    g->setData(label, nilai, tip);
    g->setSorot(sorot);
}

// ------------------------------------------------------------ Helper widget

static QLabel *buatLabel(const QString &teks, const char *nama = "")
{
    auto *l = new QLabel(teks);
    if (nama && *nama)
        l->setObjectName(nama);
    return l;
}

static QPushButton *buatTombol(const QString &teks, const char *nama = "")
{
    auto *b = new QPushButton(teks);
    if (nama && *nama)
        b->setObjectName(nama);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

static QTableWidget *buatTabel(const QStringList &kolom, int kolomStretch = -1)
{
    auto *t = new QTableWidget(0, int(kolom.size()));
    t->setHorizontalHeaderLabels(kolom);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(34);
    if (kolomStretch >= 0) {
        t->horizontalHeader()->setDefaultSectionSize(130);
        t->horizontalHeader()->setSectionResizeMode(kolomStretch, QHeaderView::Stretch);
    } else {
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    }
    return t;
}

// Kartu ringkasan: judul kecil + angka besar berwarna
static QFrame *buatKartu(const QString &judul, QLabel *&nilai, const QString &warna,
                         QLabel **judulOut = nullptr)
{
    auto *k = new QFrame;
    k->setObjectName("card");
    auto *l = new QVBoxLayout(k);
    l->setContentsMargins(18, 14, 18, 14);
    l->setSpacing(4);
    auto *j = buatLabel(judul, "cardJudul");
    nilai = new QLabel("0");
    nilai->setStyleSheet(QString("font-size: 22pt; font-weight: bold; color: %1;").arg(warna));
    l->addWidget(j);
    l->addWidget(nilai);
    if (judulOut)
        *judulOut = j;
    return k;
}

static QHBoxLayout *headerHalaman(const QString &judul, QLabel *sub, QWidget *kanan = nullptr)
{
    auto *h = new QHBoxLayout;
    auto *v = new QVBoxLayout;
    v->setSpacing(0);
    v->addWidget(buatLabel(judul, "judul"));
    sub->setObjectName("tanggal");
    v->addWidget(sub);
    h->addLayout(v);
    h->addStretch();
    if (kanan)
        h->addWidget(kanan);
    return h;
}

// ------------------------------------------------------- Konstruktor & umum

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Kasir Digital Kel.1");
    resize(1280, 800);
    setMinimumSize(1100, 700);

    auto *root = new QWidget;
    auto *lay = new QHBoxLayout(root);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    lay->addWidget(buatSidebar());

    halaman = new QStackedWidget;
    halaman->addWidget(buatHalamanDashboard());
    halaman->addWidget(buatHalamanKasir());
    halaman->addWidget(buatHalamanProduk());
    halaman->addWidget(buatHalamanLaporan());
    lay->addWidget(halaman, 1);
    setCentralWidget(root);

    connect(halaman, &QStackedWidget::currentChanged, this, &MainWindow::gantiHalaman);

    // Tema: ingat pilihan terakhir (pertama kali dibuka = mode gelap)
    terapkanTema(QSettings("KasirDigital", "KasirDigital_Kel1").value("tema/gelap", true).toBool());
    gantiHalaman(0);
}

// Ganti mode terang / gelap dan simpan pilihannya
void MainWindow::terapkanTema(bool gelap)
{
    m_gelap = gelap;
    setStyleSheet(buatTema(gelap));
    btnTema->setText(gelap ? "Mode Terang" : "Mode Gelap");
    grafik->setTema(gelap);

    const QColor warnaIkon(gelap ? "#e5e7eb" : "#374151");
    for (const IkonAksi &ik : m_ikonAksi)
        ik.label->setPixmap(gambarIkon(ik.jenis, warnaIkon));

    QSettings("KasirDigital", "KasirDigital_Kel1").setValue("tema/gelap", gelap);
}

QString MainWindow::formatRp(qlonglong nilai) const
{
    return "Rp " + angka(nilai);
}

// Ambil angka saja dari teks ("Rp 50.000" -> 50000)
qlonglong MainWindow::bacaAngka(const QString &teks) const
{
    QString t;
    for (const QChar &c : teks)
        if (c.isDigit())
            t += c;
    return t.toLongLong();
}

QWidget *MainWindow::buatSidebar()
{
    auto *bar = new QFrame;
    bar->setObjectName("sidebar");
    bar->setFixedWidth(230);
    auto *lay = new QVBoxLayout(bar);
    lay->setContentsMargins(16, 22, 16, 16);
    lay->setSpacing(6);

    auto *brand = buatLabel("Kasir Digital Kel.1", "brand");
    brand->setWordWrap(true); // nama panjang turun ke baris kedua, tidak terpotong
    lay->addWidget(brand);
    lay->addWidget(buatLabel("Aplikasi Kasir Digital", "brandSub"));
    lay->addSpacing(18);

    grupNav = new QButtonGroup(this);
    grupNav->setExclusive(true);
    const QStringList menu = {"Dashboard", "Kasir", "Produk", "Laporan"};
    for (int i = 0; i < menu.size(); ++i) {
        auto *b = buatTombol(menu[i], "nav");
        b->setCheckable(true);
        grupNav->addButton(b, i);
        lay->addWidget(b);
    }
    lay->addStretch();

    // Tombol ganti mode terang / gelap
    btnTema = buatTombol("Mode Terang", "tema");
    lay->addWidget(btnTema);
    lay->addSpacing(6);

    auto *status = buatLabel("<span style='color:#16a34a'>&#9679;</span> Terhubung ke SQL Server",
                             "brandSub");
    lay->addWidget(status);

    connect(grupNav, &QButtonGroup::idClicked, this,
            [this](int id) { halaman->setCurrentIndex(id); });
    connect(btnTema, &QPushButton::clicked, this, [this]() { terapkanTema(!m_gelap); });
    return bar;
}

void MainWindow::gantiHalaman(int index)
{
    switch (index) {
    case 0: segarkanDashboard(); break;
    case 1: editKode->setFocus(); break;
    case 2: muatProduk(); break;
    case 3: tampilkanLaporan(); break;
    default: break;
    }
    if (auto *b = grupNav->button(index))
        b->setChecked(true);
}

// Isi QTableWidget dari hasil query. kolomRp = tampil "Rp ...", kolomKanan = rata kanan.
// Nilai asli disimpan di Qt::UserRole (dipakai untuk ringkasan, CSV, dan PDF).
void MainWindow::isiTabel(QTableWidget *tabel, QSqlQuery &q,
                          const QList<int> &kolomRp, const QList<int> &kolomKanan)
{
    tabel->setRowCount(0);
    const int jumlahKolom = tabel->columnCount();
    while (q.next()) {
        const int r = tabel->rowCount();
        tabel->insertRow(r);
        for (int c = 0; c < jumlahKolom; ++c) {
            const QVariant v = q.value(c);
            const bool rp = kolomRp.contains(c);
            auto *item = new QTableWidgetItem(rp ? formatRp(v.toLongLong()) : v.toString());
            if (rp || kolomKanan.contains(c))
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            item->setData(Qt::UserRole, v);
            tabel->setItem(r, c, item);
        }
    }
}

// ================================================================ DASHBOARD

QPushButton *MainWindow::buatTombolAksi(const QString &teks, int jenisIkon)
{
    auto *b = buatTombol("", "aksi");
    b->setMinimumHeight(88);
    auto *l = new QVBoxLayout(b);
    l->setContentsMargins(8, 12, 8, 12);
    l->setSpacing(6);

    auto *ikon = new QLabel;
    ikon->setAlignment(Qt::AlignCenter);
    ikon->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *tulisan = new QLabel(teks);
    tulisan->setAlignment(Qt::AlignCenter);
    tulisan->setAttribute(Qt::WA_TransparentForMouseEvents);
    tulisan->setStyleSheet("font-weight: bold;");
    l->addWidget(ikon);
    l->addWidget(tulisan);

    IkonAksi ik;
    ik.label = ikon;
    ik.jenis = jenisIkon;
    m_ikonAksi.append(ik);
    return b;
}

QWidget *MainWindow::buatHalamanDashboard()
{
    // Isi dashboard bisa lebih tinggi dari jendela, jadi dibungkus area scroll
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    // ---- Header: judul + filter periode
    lblTglDash = new QLabel;
    auto *kananHeader = new QWidget;
    auto *kh = new QHBoxLayout(kananHeader);
    kh->setContentsMargins(0, 0, 0, 0);
    kh->setSpacing(8);

    grupPeriode = new QButtonGroup(this);
    grupPeriode->setExclusive(true);
    const QStringList namaPeriode = {"Hari Ini", "7 Hari", "Bulan Ini", "Tahun Ini"};
    for (int i = 0; i < namaPeriode.size(); ++i) {
        auto *b = buatTombol(namaPeriode[i], "periode");
        b->setCheckable(true);
        b->setChecked(i == 0);
        grupPeriode->addButton(b, i);
        kh->addWidget(b);
    }
    auto *btnSegar = buatTombol("Segarkan");
    kh->addWidget(btnSegar);
    root->addLayout(headerHalaman("Dashboard", lblTglDash, kananHeader));

    // ---- Kartu ringkasan: baris 1 = penjualan, baris 2 = stok
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(14);
    grid->addWidget(buatKartu("Pemasukan", lblDashPemasukan, "#1e88e5", &judulPemasukan), 0, 0);
    grid->addWidget(buatKartu("Keuntungan", lblDashKeuntungan, "#16a34a", &judulKeuntungan), 0, 1);
    grid->addWidget(buatKartu("Transaksi", lblDashTransaksi, "#7c3aed", &judulTransaksi), 0, 2);
    grid->addWidget(buatKartu("Item Terjual", lblDashItem, "#f97316", &judulItem), 0, 3);
    grid->addWidget(buatKartu("Stok Aman", lblDashStokAman, "#14b8a6"), 1, 0);
    grid->addWidget(buatKartu("Stok Menipis", lblDashStokMenipis, "#ef4444"), 1, 1);
    grid->addWidget(buatKartu("Stok Habis", lblDashStokHabis, "#64748b"), 1, 2);
    grid->addWidget(buatKartu("Total Produk", lblDashTotalProduk, "#0284c7"), 1, 3);
    for (int c = 0; c < 4; ++c)
        grid->setColumnStretch(c, 1);
    root->addLayout(grid);

    // ---- Grafik pemasukan + produk terlaris
    auto *barisGrafik = new QHBoxLayout;
    barisGrafik->setSpacing(14);

    auto *kartuGrafik = new QFrame;
    kartuGrafik->setObjectName("card");
    auto *gl = new QVBoxLayout(kartuGrafik);
    gl->setContentsMargins(18, 14, 18, 14);
    judulGrafik = buatLabel("Grafik Pemasukan", "bagian");
    gl->addWidget(judulGrafik);
    grafik = new GrafikBatang;
    gl->addWidget(grafik, 1);
    barisGrafik->addWidget(kartuGrafik, 3);

    auto *kartuTerlaris = new QFrame;
    kartuTerlaris->setObjectName("card");
    auto *tl = new QVBoxLayout(kartuTerlaris);
    tl->setContentsMargins(18, 14, 18, 14);
    tl->setSpacing(10);
    judulTerlaris = buatLabel("Produk Terlaris", "bagian");
    tl->addWidget(judulTerlaris);
    for (int i = 0; i < 5; ++i) {
        lblTerlaris[i] = buatLabel("", "rankTeks");
        tl->addWidget(lblTerlaris[i]);
    }
    tl->addStretch();
    barisGrafik->addWidget(kartuTerlaris, 2);
    root->addLayout(barisGrafik);

    // ---- Transaksi terbaru
    auto *kartuTrx = new QFrame;
    kartuTrx->setObjectName("card");
    auto *tx = new QVBoxLayout(kartuTrx);
    tx->setContentsMargins(18, 14, 18, 14);
    tx->addWidget(buatLabel("Transaksi Terbaru", "bagian"));
    tblDashTrx = buatTabel({"No. Struk", "Waktu", "Item", "Total"});
    tblDashTrx->setMinimumHeight(260);
    tblDashTrx->setStyleSheet("QTableWidget { border: none; }");
    tx->addWidget(tblDashTrx);
    root->addWidget(kartuTrx);

    // ---- Aksi cepat
    root->addWidget(buatLabel("Aksi Cepat", "bagian"));
    auto *barisAksi = new QHBoxLayout;
    barisAksi->setSpacing(14);
    auto *btnBaru = buatTombolAksi("Transaksi Baru", 0);
    auto *btnProduk = buatTombolAksi("Tambah Produk", 1);
    auto *btnLaporan = buatTombolAksi("Laporan", 2);
    barisAksi->addWidget(btnBaru);
    barisAksi->addWidget(btnProduk);
    barisAksi->addWidget(btnLaporan);
    root->addLayout(barisAksi);
    root->addStretch();

    scroll->setWidget(page);

    connect(btnSegar, &QPushButton::clicked, this, &MainWindow::segarkanDashboard);
    connect(grupPeriode, &QButtonGroup::idClicked, this, [this](int id) {
        periodeAktif = id;
        segarkanDashboard();
    });
    connect(btnBaru, &QPushButton::clicked, this, [this]() { halaman->setCurrentIndex(1); });
    connect(btnProduk, &QPushButton::clicked, this, [this]() {
        halaman->setCurrentIndex(2);
        editPKode->setFocus();
    });
    connect(btnLaporan, &QPushButton::clicked, this, [this]() { halaman->setCurrentIndex(3); });

    return scroll;
}

void MainWindow::segarkanDashboard()
{
    const QDate hariIni = QDate::currentDate();
    lblTglDash->setText(QLocale(QLocale::Indonesian)
                            .toString(hariIni, QStringLiteral("dddd, d MMMM yyyy")));

    // Rentang periode (tanggal akhir tidak ikut dihitung)
    QDate mulai = hariIni;
    QDate akhir = hariIni.addDays(1);
    QString nama = "Hari Ini";
    switch (periodeAktif) {
    case 1:
        mulai = hariIni.addDays(-6);
        nama = "7 Hari Terakhir";
        break;
    case 2:
        mulai = QDate(hariIni.year(), hariIni.month(), 1);
        akhir = mulai.addMonths(1);
        nama = "Bulan Ini";
        break;
    case 3:
        mulai = QDate(hariIni.year(), 1, 1);
        akhir = mulai.addYears(1);
        nama = "Tahun Ini";
        break;
    default:
        break;
    }
    const QVariantList rng = {mulai.toString("yyyy-MM-dd"), akhir.toString("yyyy-MM-dd")};

    // ---- Kartu penjualan (mengikuti periode)
    judulPemasukan->setText("Pemasukan " + nama);
    judulKeuntungan->setText("Keuntungan " + nama);
    judulTransaksi->setText("Transaksi " + nama);
    judulItem->setText("Item Terjual " + nama);

    lblDashPemasukan->setText(formatRp(nilaiTunggal(
                                           "SELECT ISNULL(SUM(total),0) FROM transaksi "
                                           "WHERE waktu >= CAST(? AS DATE) AND waktu < CAST(? AS DATE)", rng).toLongLong()));

    // Keuntungan = subtotal - (jumlah x harga beli saat transaksi)
    lblDashKeuntungan->setText(formatRp(nilaiTunggal(
                                            "SELECT ISNULL(SUM(d.subtotal - d.qty * d.hpp),0) FROM detail d "
                                            "JOIN transaksi t ON t.id = d.transaksi_id "
                                            "WHERE t.waktu >= CAST(? AS DATE) AND t.waktu < CAST(? AS DATE)", rng).toLongLong()));

    lblDashTransaksi->setText(QString::number(nilaiTunggal(
                                                  "SELECT COUNT(*) FROM transaksi "
                                                  "WHERE waktu >= CAST(? AS DATE) AND waktu < CAST(? AS DATE)", rng).toLongLong()));

    lblDashItem->setText(QString::number(nilaiTunggal(
                                             "SELECT ISNULL(SUM(d.qty),0) FROM detail d "
                                             "JOIN transaksi t ON t.id = d.transaksi_id "
                                             "WHERE t.waktu >= CAST(? AS DATE) AND t.waktu < CAST(? AS DATE)", rng).toLongLong()));

    // ---- Status stok produk
    lblDashStokAman->setText(QString::number(nilaiTunggal(
                                                 "SELECT COUNT(*) FROM produk WHERE stok > ?", {BATAS_STOK}).toLongLong()));
    lblDashStokMenipis->setText(QString::number(nilaiTunggal(
                                                    "SELECT COUNT(*) FROM produk WHERE stok > 0 AND stok <= ?", {BATAS_STOK}).toLongLong()));
    lblDashStokHabis->setText(QString::number(nilaiTunggal(
                                                  "SELECT COUNT(*) FROM produk WHERE stok <= 0").toLongLong()));
    lblDashTotalProduk->setText(QString::number(nilaiTunggal(
                                                    "SELECT COUNT(*) FROM produk").toLongLong()));

    // ---- Grafik pemasukan
    judulGrafik->setText("Grafik Pemasukan (" + nama + ")");
    isiGrafik(grafik, periodeAktif, hariIni, mulai, akhir);

    // ---- Produk terlaris (5 teratas)
    judulTerlaris->setText("Produk Terlaris (" + nama + ")");
    int jumlah = 0;
    {
        QSqlQuery q;
        q.prepare("SELECT TOP 5 p.nama, SUM(d.qty) FROM detail d "
                  "JOIN transaksi t ON t.id = d.transaksi_id "
                  "JOIN produk p ON p.id = d.produk_id "
                  "WHERE t.waktu >= CAST(? AS DATE) AND t.waktu < CAST(? AS DATE) "
                  "GROUP BY p.id, p.nama ORDER BY SUM(d.qty) DESC");
        q.addBindValue(rng[0]);
        q.addBindValue(rng[1]);
        if (q.exec()) {
            while (q.next() && jumlah < 5) {
                lblTerlaris[jumlah]->setText(
                    QString("%1. %2 %3 %4 terjual")
                        .arg(QString::number(jumlah + 1), q.value(0).toString(),
                             QString(QChar(0x2014)), QString::number(q.value(1).toLongLong())));
                ++jumlah;
            }
        }
        q.finish();
    }
    for (int j = jumlah; j < 5; ++j)
        lblTerlaris[j]->setText(j == 0 ? "Belum ada penjualan pada periode ini" : "");

    // ---- Transaksi terbaru (10 terakhir pada periode)
    {
        QSqlQuery q;
        q.prepare("SELECT TOP 10 RIGHT('000000' + CAST(t.id AS VARCHAR(10)), 6), "
                  "CASE WHEN CAST(t.waktu AS DATE) = CAST(GETDATE() AS DATE) "
                  "THEN CONVERT(VARCHAR(8), t.waktu, 108) "
                  "ELSE CONVERT(VARCHAR(5), t.waktu, 105) + ' ' + CONVERT(VARCHAR(5), t.waktu, 108) END, "
                  "(SELECT ISNULL(SUM(d.qty),0) FROM detail d WHERE d.transaksi_id = t.id), "
                  "t.total FROM transaksi t "
                  "WHERE t.waktu >= CAST(? AS DATE) AND t.waktu < CAST(? AS DATE) "
                  "ORDER BY t.id DESC");
        q.addBindValue(rng[0]);
        q.addBindValue(rng[1]);
        if (q.exec())
            isiTabel(tblDashTrx, q, {3}, {2});
        q.finish();
    }
}

// ================================================================== KASIR

QWidget *MainWindow::buatHalamanKasir()
{
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(14);

    root->addLayout(headerHalaman("Kasir", buatLabel("Catat transaksi dan pembayaran")));

    auto *isi = new QHBoxLayout;
    isi->setSpacing(18);

    // ---- Kiri: input produk + keranjang
    auto *kiri = new QVBoxLayout;
    auto *input = new QHBoxLayout;
    editKode = new QLineEdit;
    editKode->setPlaceholderText("Kode atau nama produk, lalu tekan Enter");
    spinQty = new QSpinBox;
    spinQty->setRange(1, 9999);
    auto *btnTambah = buatTombol("Tambah", "utama");
    auto *btnHapus = buatTombol("Hapus Item", "bahaya");
    input->addWidget(editKode, 1);
    input->addWidget(buatLabel("Qty"));
    input->addWidget(spinQty);
    input->addWidget(btnTambah);
    input->addWidget(btnHapus);
    kiri->addLayout(input);

    tblKeranjang = buatTabel({"Kode", "Nama Produk", "Qty", "Harga", "Subtotal"}, 1);
    kiri->addWidget(tblKeranjang, 1);
    isi->addLayout(kiri, 1);

    // ---- Kanan: panel pembayaran
    auto *panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(330);
    auto *pl = new QVBoxLayout(panel);
    pl->setContentsMargins(20, 20, 20, 20);
    pl->setSpacing(6);

    pl->addWidget(buatLabel("Total Belanja", "cardJudul"));
    lblTotal = new QLabel(formatRp(0));
    lblTotal->setStyleSheet("font-size: 26pt; font-weight: bold; color: #1e88e5;");
    pl->addWidget(lblTotal);
    pl->addSpacing(10);

    pl->addWidget(buatLabel("Uang Diterima", "cardJudul"));
    editBayar = new QLineEdit;
    editBayar->setPlaceholderText("0");
    editBayar->setStyleSheet("font-size: 16pt; font-weight: bold;");
    pl->addWidget(editBayar);

    // Tombol uang cepat
    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    auto *btnPas = buatTombol("Uang Pas");
    grid->addWidget(btnPas, 0, 0);
    connect(btnPas, &QPushButton::clicked, this, [this]() {
        editBayar->setText(QString::number(m_total));
    });
    const QList<int> cepat = {20000, 50000, 100000};
    for (int i = 0; i < cepat.size(); ++i) {
        const int nominal = cepat[i];
        auto *b = buatTombol(angka(nominal));
        grid->addWidget(b, (i + 1) / 2, (i + 1) % 2);
        connect(b, &QPushButton::clicked, this, [this, nominal]() {
            editBayar->setText(QString::number(nominal));
        });
    }
    pl->addLayout(grid);
    pl->addSpacing(10);

    lblKembaliJudul = buatLabel("Kembalian", "cardJudul");
    pl->addWidget(lblKembaliJudul);
    lblKembali = new QLabel(formatRp(0));
    lblKembali->setStyleSheet(GAYA_KEMBALI_OK);
    pl->addWidget(lblKembali);
    pl->addStretch();

    auto *btnBayar = buatTombol("Bayar dan Cetak Struk", "utama");
    btnBayar->setMinimumHeight(48);
    auto *btnBatal = buatTombol("Batalkan Transaksi");
    pl->addWidget(btnBayar);
    pl->addWidget(btnBatal);
    isi->addWidget(panel);

    root->addLayout(isi, 1);

    connect(btnTambah, &QPushButton::clicked, this, &MainWindow::tambahItem);
    connect(editKode, &QLineEdit::returnPressed, this, &MainWindow::tambahItem);
    connect(btnHapus, &QPushButton::clicked, this, &MainWindow::hapusItem);
    connect(editBayar, &QLineEdit::textChanged, this, &MainWindow::hitungKembali);
    connect(editBayar, &QLineEdit::returnPressed, this, &MainWindow::simpanTransaksi);
    connect(btnBayar, &QPushButton::clicked, this, &MainWindow::simpanTransaksi);
    connect(btnBatal, &QPushButton::clicked, this, &MainWindow::batalTransaksi);

    return page;
}

void MainWindow::isiBaris(int row, const QString &kode, const QString &nama,
                          int qty, qlonglong harga)
{
    auto setCell = [&](int col, const QString &teks, bool kanan, const QVariant &data = QVariant()) {
        auto *item = new QTableWidgetItem(teks);
        if (kanan)
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (data.isValid())
            item->setData(Qt::UserRole, data);
        tblKeranjang->setItem(row, col, item);
    };

    setCell(0, kode, false);
    setCell(1, nama, false);
    setCell(2, QString::number(qty), true, qty);
    setCell(3, formatRp(harga), true, harga);
    setCell(4, formatRp(harga * qty), true, harga * qty);
}

void MainWindow::tambahItem()
{
    const QString input = editKode->text().trimmed();
    if (input.isEmpty())
        return;

    QString kode, nama;
    qlonglong harga = 0;
    int stok = 0;
    bool ketemu = false;

    // 1) Cari berdasarkan kode persis
    {
        QSqlQuery q;
        q.prepare("SELECT kode, nama, harga, stok FROM produk WHERE kode = ?");
        q.addBindValue(input);
        if (q.exec() && q.next()) {
            kode = q.value(0).toString();
            nama = q.value(1).toString();
            harga = q.value(2).toLongLong();
            stok = q.value(3).toInt();
            ketemu = true;
        }
        q.finish();
    }

    // 2) Kalau tidak ada, cari berdasarkan nama
    if (!ketemu) {
        QSqlQuery q;
        q.prepare("SELECT TOP 2 kode, nama, harga, stok FROM produk WHERE nama LIKE ?");
        q.addBindValue("%" + input + "%");
        int jumlah = 0;
        if (q.exec()) {
            while (q.next()) {
                if (++jumlah == 1) {
                    kode = q.value(0).toString();
                    nama = q.value(1).toString();
                    harga = q.value(2).toLongLong();
                    stok = q.value(3).toInt();
                }
            }
        }
        q.finish();

        if (jumlah == 0) {
            QMessageBox::warning(this, "Gagal", "Produk tidak ditemukan.");
            editKode->selectAll();
            return;
        }
        if (jumlah > 1) {
            QMessageBox::information(this, "Info",
                                     "Ada beberapa produk yang cocok. Ketik kode produk atau nama yang lebih lengkap.");
            return;
        }
    }

    const int qty = spinQty->value();

    // Produk yang sama digabung di keranjang
    int row = -1;
    int qtyAda = 0;
    for (int i = 0; i < tblKeranjang->rowCount(); ++i) {
        if (tblKeranjang->item(i, 0)->text() == kode) {
            row = i;
            qtyAda = tblKeranjang->item(i, 2)->data(Qt::UserRole).toInt();
            break;
        }
    }

    if (qtyAda + qty > stok) {
        QMessageBox::warning(this, "Gagal",
                             QString("Stok tidak cukup. Stok tersisa: %1").arg(stok));
        return;
    }

    if (row < 0) {
        row = tblKeranjang->rowCount();
        tblKeranjang->insertRow(row);
    }
    isiBaris(row, kode, nama, qtyAda + qty, harga);

    editKode->clear();
    spinQty->setValue(1);
    editKode->setFocus();
    hitungTotal();
}

void MainWindow::hapusItem()
{
    const int row = tblKeranjang->currentRow();
    if (row < 0)
        return;
    tblKeranjang->removeRow(row);
    hitungTotal();
}

void MainWindow::batalTransaksi()
{
    tblKeranjang->setRowCount(0);
    editBayar->clear();
    hitungTotal();
    editKode->setFocus();
}

void MainWindow::hitungTotal()
{
    m_total = 0;
    for (int i = 0; i < tblKeranjang->rowCount(); ++i)
        m_total += tblKeranjang->item(i, 4)->data(Qt::UserRole).toLongLong();
    lblTotal->setText(formatRp(m_total));
    hitungKembali();
}

void MainWindow::hitungKembali()
{
    const qlonglong bayar = bacaAngka(editBayar->text());
    const qlonglong selisih = bayar - m_total;

    if (bayar > 0 && selisih < 0) {
        lblKembaliJudul->setText("Kurang");
        lblKembali->setText(formatRp(-selisih));
        lblKembali->setStyleSheet(GAYA_KEMBALI_KURANG);
    } else {
        lblKembaliJudul->setText("Kembalian");
        lblKembali->setText(formatRp(bayar > 0 ? selisih : 0));
        lblKembali->setStyleSheet(GAYA_KEMBALI_OK);
    }
}

void MainWindow::simpanTransaksi()
{
    if (tblKeranjang->rowCount() == 0) {
        QMessageBox::warning(this, "Gagal", "Keranjang masih kosong.");
        return;
    }

    const qlonglong bayar = bacaAngka(editBayar->text());
    if (bayar < m_total) {
        QMessageBox::warning(this, "Gagal", "Uang yang diterima kurang dari total.");
        editBayar->setFocus();
        return;
    }

    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();

    const QString waktu = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    QString galat;
    bool ok = true;
    qlonglong trxId = 0;

    // Simpan header transaksi (ID baru diambil lewat OUTPUT)
    {
        QSqlQuery q;
        q.prepare("INSERT INTO transaksi(waktu,total,bayar) OUTPUT INSERTED.id VALUES(?,?,?)");
        q.addBindValue(waktu);
        q.addBindValue(m_total);
        q.addBindValue(bayar);
        ok = q.exec() && q.next();
        if (ok)
            trxId = q.value(0).toLongLong();
        else
            galat = q.lastError().text();
        q.finish();
    }

    // Simpan detail + kurangi stok
    for (int i = 0; ok && i < tblKeranjang->rowCount(); ++i) {
        const QString kode = tblKeranjang->item(i, 0)->text();
        const int qty = tblKeranjang->item(i, 2)->data(Qt::UserRole).toInt();
        const qlonglong sub = tblKeranjang->item(i, 4)->data(Qt::UserRole).toLongLong();

        int pid = 0;
        qlonglong hpp = 0;
        {
            QSqlQuery p;
            p.prepare("SELECT id, harga_beli FROM produk WHERE kode = ?");
            p.addBindValue(kode);
            if (p.exec() && p.next()) {
                pid = p.value(0).toInt();
                hpp = p.value(1).toLongLong();
            } else {
                ok = false;
                galat = "Produk " + kode + " tidak ditemukan.";
            }
            p.finish();
        }
        if (!ok)
            break;

        {
            QSqlQuery d;
            d.prepare("INSERT INTO detail(transaksi_id,produk_id,qty,subtotal,hpp) VALUES(?,?,?,?,?)");
            d.addBindValue(trxId);
            d.addBindValue(pid);
            d.addBindValue(qty);
            d.addBindValue(sub);
            d.addBindValue(hpp);
            ok = d.exec();
            if (!ok)
                galat = d.lastError().text();
            d.finish();
        }
        if (!ok)
            break;

        {
            QSqlQuery s;
            s.prepare("UPDATE produk SET stok = stok - ? WHERE id = ? AND stok >= ?");
            s.addBindValue(qty);
            s.addBindValue(pid);
            s.addBindValue(qty);
            ok = s.exec() && s.numRowsAffected() == 1;
            if (!ok)
                galat = s.lastError().text().isEmpty()
                            ? "Stok " + kode + " tidak cukup."
                            : s.lastError().text();
            s.finish();
        }
    }

    if (!ok) {
        db.rollback();
        QMessageBox::critical(this, "Error", "Transaksi gagal disimpan.\n" + galat);
        return;
    }
    db.commit();

    // Susun struk dulu (butuh isi keranjang), baru reset form dan tampilkan struk
    const QString teks = buatTeksStruk(QString("%1").arg(trxId, 6, 10, QChar('0')),
                                       waktu, bayar);
    batalTransaksi();
    tampilkanStruk(teks);
}

// ================================================================= PRODUK

QWidget *MainWindow::buatHalamanProduk()
{
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(14);

    root->addLayout(headerHalaman("Produk", buatLabel("Kelola data produk, harga beli, dan stok")));

    // Form tambah produk
    auto *form = new QFrame;
    form->setObjectName("panel");
    auto *fl = new QHBoxLayout(form);
    fl->setContentsMargins(14, 12, 14, 12);
    fl->setSpacing(10);
    editPKode = new QLineEdit;
    editPKode->setPlaceholderText("Kode");
    editPKode->setMaximumWidth(110);
    editPNama = new QLineEdit;
    editPNama->setPlaceholderText("Nama produk");
    editPHarga = new QLineEdit;
    editPHarga->setPlaceholderText("Harga jual");
    editPHarga->setMaximumWidth(130);
    editPModal = new QLineEdit;
    editPModal->setPlaceholderText("Harga beli");
    editPModal->setMaximumWidth(130);
    spinPStok = new QSpinBox;
    spinPStok->setRange(0, 999999);
    auto *btnTambah = buatTombol("Tambah Produk", "utama");
    fl->addWidget(editPKode);
    fl->addWidget(editPNama, 1);
    fl->addWidget(editPHarga);
    fl->addWidget(editPModal);
    fl->addWidget(buatLabel("Stok"));
    fl->addWidget(spinPStok);
    fl->addWidget(btnTambah);
    root->addWidget(form);

    // Pencarian + filter stok + hapus
    auto *baris = new QHBoxLayout;
    editCari = new QLineEdit;
    editCari->setPlaceholderText("Cari produk (kode atau nama)...");
    comboStok = new QComboBox;
    comboStok->addItems({"Semua stok", "Stok aman", "Stok menipis", "Stok habis"});
    auto *btnHapus = buatTombol("Hapus Terpilih", "bahaya");
    baris->addWidget(editCari, 1);
    baris->addWidget(comboStok);
    baris->addWidget(btnHapus);
    root->addLayout(baris);

    // Tabel produk (bisa diedit langsung, otomatis tersimpan)
    modelProduk = new QSqlTableModel(this);
    modelProduk->setTable("produk");
    modelProduk->setEditStrategy(QSqlTableModel::OnFieldChange);
    muatProduk();
    modelProduk->setHeaderData(1, Qt::Horizontal, "Kode");
    modelProduk->setHeaderData(2, Qt::Horizontal, "Nama Produk");
    modelProduk->setHeaderData(3, Qt::Horizontal, "Harga Jual");
    modelProduk->setHeaderData(4, Qt::Horizontal, "Stok");
    modelProduk->setHeaderData(5, Qt::Horizontal, "Harga Beli");

    tblProduk = new QTableView;
    tblProduk->setModel(modelProduk);
    tblProduk->hideColumn(0); // kolom id
    tblProduk->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblProduk->setSelectionMode(QAbstractItemView::SingleSelection);
    tblProduk->setAlternatingRowColors(true);
    tblProduk->setShowGrid(false);
    tblProduk->verticalHeader()->setVisible(false);
    tblProduk->verticalHeader()->setDefaultSectionSize(34);
    tblProduk->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    root->addWidget(tblProduk, 1);

    root->addWidget(buatLabel("Tip: klik dua kali sel pada tabel untuk mengubah data. "
                              "Perubahan langsung tersimpan. Isi Harga Beli supaya "
                              "Keuntungan di Dashboard terhitung.", "tanggal"));

    connect(btnTambah, &QPushButton::clicked, this, &MainWindow::tambahProduk);
    connect(btnHapus, &QPushButton::clicked, this, &MainWindow::hapusProduk);
    connect(editCari, &QLineEdit::textChanged, this, &MainWindow::terapkanFilterProduk);
    connect(comboStok, &QComboBox::currentIndexChanged, this, &MainWindow::terapkanFilterProduk);

    return page;
}

// Muat ulang model dan ambil semua baris (supaya tidak ada hasil query yang
// menggantung saat query lain dijalankan di koneksi yang sama)
void MainWindow::muatProduk()
{
    modelProduk->select();
    while (modelProduk->canFetchMore())
        modelProduk->fetchMore();
}

// Gabungan pencarian teks dan filter status stok
void MainWindow::terapkanFilterProduk()
{
    QString t = editCari->text().trimmed();
    t.replace("'", "''");

    QStringList syarat;
    if (!t.isEmpty())
        syarat << "(kode LIKE '%" + t + "%' OR nama LIKE '%" + t + "%')";

    switch (comboStok->currentIndex()) {
    case 1: syarat << QString("stok > %1").arg(BATAS_STOK); break;
    case 2: syarat << QString("(stok > 0 AND stok <= %1)").arg(BATAS_STOK); break;
    case 3: syarat << QString("stok <= 0"); break;
    default: break;
    }

    modelProduk->setFilter(syarat.join(" AND "));
    muatProduk();
}

void MainWindow::tambahProduk()
{
    const QString kode = editPKode->text().trimmed();
    const QString nama = editPNama->text().trimmed();
    const qlonglong harga = bacaAngka(editPHarga->text());
    const qlonglong modal = bacaAngka(editPModal->text());

    if (kode.isEmpty() || nama.isEmpty() || harga <= 0) {
        QMessageBox::warning(this, "Gagal", "Kode, nama, dan harga jual wajib diisi dengan benar.");
        return;
    }

    bool ok;
    {
        QSqlQuery q;
        q.prepare("INSERT INTO produk(kode,nama,harga,stok,harga_beli) VALUES(?,?,?,?,?)");
        q.addBindValue(kode);
        q.addBindValue(nama);
        q.addBindValue(harga);
        q.addBindValue(spinPStok->value());
        q.addBindValue(modal);
        ok = q.exec();
        q.finish();
    }
    if (!ok) {
        QMessageBox::warning(this, "Gagal", "Produk gagal disimpan. Kode mungkin sudah dipakai.");
        return;
    }

    muatProduk();
    editPKode->clear();
    editPNama->clear();
    editPHarga->clear();
    editPModal->clear();
    spinPStok->setValue(0);
    editPKode->setFocus();
}

void MainWindow::hapusProduk()
{
    const QModelIndex idx = tblProduk->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, "Info", "Pilih produk yang mau dihapus dulu.");
        return;
    }

    const QString nama = modelProduk->data(modelProduk->index(idx.row(), 2)).toString();
    if (QMessageBox::question(this, "Konfirmasi", QString("Hapus produk \"%1\"?").arg(nama))
        != QMessageBox::Yes)
        return;

    if (!modelProduk->removeRow(idx.row()))
        QMessageBox::warning(this, "Gagal",
                             "Produk tidak bisa dihapus. Kemungkinan produk ini sudah pernah dipakai dalam transaksi.");
    muatProduk();
}

// ================================================================ LAPORAN

QWidget *MainWindow::buatHalamanLaporan()
{
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    root->addLayout(headerHalaman("Laporan Penjualan",
                                  buatLabel("Rekap transaksi harian atau bulanan")));

    // Filter
    auto *panel = new QFrame;
    panel->setObjectName("panel");
    auto *fl = new QHBoxLayout(panel);
    fl->setContentsMargins(14, 12, 14, 12);
    fl->setSpacing(10);

    comboJenis = new QComboBox;
    comboJenis->addItems({"Harian", "Bulanan"});
    dateLaporan = new QDateEdit(QDate::currentDate());
    dateLaporan->setCalendarPopup(true);
    dateLaporan->setLocale(QLocale(QLocale::Indonesian));
    dateLaporan->setDisplayFormat("dd MMMM yyyy");
    auto *btnTampil = buatTombol("Tampilkan", "utama");
    auto *btnCsv = buatTombol("Ekspor CSV");
    auto *btnPdf = buatTombol("Simpan PDF");

    fl->addWidget(buatLabel("Jenis"));
    fl->addWidget(comboJenis);
    fl->addWidget(buatLabel("Periode"));
    fl->addWidget(dateLaporan);
    fl->addWidget(btnTampil);
    fl->addStretch();
    fl->addWidget(btnCsv);
    fl->addWidget(btnPdf);
    root->addWidget(panel);

    // Ringkasan
    auto *kartu = new QHBoxLayout;
    kartu->setSpacing(16);
    kartu->addWidget(buatKartu("Jumlah Transaksi", lblLapTrx, "#16a34a"));
    kartu->addWidget(buatKartu("Item Terjual", lblLapItem, "#7c3aed"));
    kartu->addWidget(buatKartu("Total Pemasukan", lblLapTotal, "#1565c0"));
    root->addLayout(kartu);

    tblLaporan = buatTabel({"No. Struk", "Jam", "Jumlah Item", "Total", "Bayar", "Kembali"});
    root->addWidget(tblLaporan, 1);

    connect(comboJenis, &QComboBox::currentIndexChanged, this, &MainWindow::ubahJenisLaporan);
    connect(dateLaporan, &QDateEdit::dateChanged, this, &MainWindow::tampilkanLaporan);
    connect(btnTampil, &QPushButton::clicked, this, &MainWindow::tampilkanLaporan);
    connect(btnCsv, &QPushButton::clicked, this, &MainWindow::eksporCsv);
    connect(btnPdf, &QPushButton::clicked, this, &MainWindow::simpanPdfLaporan);

    return page;
}

void MainWindow::ubahJenisLaporan()
{
    dateLaporan->setDisplayFormat(comboJenis->currentIndex() == 0 ? "dd MMMM yyyy" : "MMMM yyyy");
    tampilkanLaporan();
}

void MainWindow::tampilkanLaporan()
{
    const bool harian = comboJenis->currentIndex() == 0;
    const QDate tgl = dateLaporan->date();
    const QLocale lokal(QLocale::Indonesian);

    QStringList kolom;
    QSqlQuery q;
    if (harian) {
        kolom = QStringList{"No. Struk", "Jam", "Jumlah Item", "Total", "Bayar", "Kembali"};
        q.prepare("SELECT RIGHT('000000' + CAST(t.id AS VARCHAR(10)), 6), "
                  "CONVERT(VARCHAR(8), t.waktu, 108), "
                  "(SELECT ISNULL(SUM(d.qty),0) FROM detail d WHERE d.transaksi_id = t.id), "
                  "t.total, t.bayar, t.bayar - t.total "
                  "FROM transaksi t "
                  "WHERE CAST(t.waktu AS DATE) = CAST(? AS DATE) ORDER BY t.id");
        q.addBindValue(tgl.toString("yyyy-MM-dd"));
        m_judulLaporan = "Laporan Penjualan Harian - " + lokal.toString(tgl, QStringLiteral("dddd, d MMMM yyyy"));
    } else {
        kolom = QStringList{"Tanggal", "Jumlah Transaksi", "Item Terjual", "Total Pemasukan"};
        q.prepare("SELECT CONVERT(VARCHAR(10), x.tgl, 105), COUNT(*), SUM(x.item), SUM(x.total) "
                  "FROM (SELECT CAST(t.waktu AS DATE) AS tgl, t.total AS total, "
                  "(SELECT ISNULL(SUM(d.qty),0) FROM detail d WHERE d.transaksi_id = t.id) AS item "
                  "FROM transaksi t WHERE YEAR(t.waktu) = ? AND MONTH(t.waktu) = ?) x "
                  "GROUP BY x.tgl ORDER BY x.tgl");
        q.addBindValue(tgl.year());
        q.addBindValue(tgl.month());
        m_judulLaporan = "Laporan Penjualan Bulanan - " + lokal.toString(tgl, QStringLiteral("MMMM yyyy"));
    }

    tblLaporan->clear();
    tblLaporan->setColumnCount(int(kolom.size()));
    tblLaporan->setHorizontalHeaderLabels(kolom);
    tblLaporan->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    if (!q.exec()) {
        QMessageBox::warning(this, "Error", "Gagal membaca data laporan:\n" + q.lastError().text());
        return;
    }
    if (harian)
        isiTabel(tblLaporan, q, {3, 4, 5}, {2});
    else
        isiTabel(tblLaporan, q, {3}, {1, 2});
    q.finish();

    // Ringkasan dari isi tabel
    qlonglong nTrx = 0, nItem = 0, nTotal = 0;
    for (int r = 0; r < tblLaporan->rowCount(); ++r) {
        auto nilai = [&](int c) { return tblLaporan->item(r, c)->data(Qt::UserRole).toLongLong(); };
        if (harian) {
            nTrx += 1;
            nItem += nilai(2);
            nTotal += nilai(3);
        } else {
            nTrx += nilai(1);
            nItem += nilai(2);
            nTotal += nilai(3);
        }
    }
    lblLapTrx->setText(QString::number(nTrx));
    lblLapItem->setText(QString::number(nItem));
    lblLapTotal->setText(formatRp(nTotal));
}

void MainWindow::eksporCsv()
{
    if (tblLaporan->rowCount() == 0) {
        QMessageBox::information(this, "Info", "Tidak ada data untuk diekspor.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, "Simpan CSV", "laporan.csv",
                                                      "CSV (*.csv)");
    if (path.isEmpty())
        return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Gagal", "File tidak bisa ditulis.");
        return;
    }

    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out.setGenerateByteOrderMark(true); // supaya terbaca benar di Excel

    auto kutip = [](QString s) {
        s.replace('"', "\"\"");
        return "\"" + s + "\"";
    };

    QStringList judul;
    for (int c = 0; c < tblLaporan->columnCount(); ++c)
        judul << kutip(tblLaporan->horizontalHeaderItem(c)->text());
    out << judul.join(QChar(';')) << "\n";

    for (int r = 0; r < tblLaporan->rowCount(); ++r) {
        QStringList baris;
        for (int c = 0; c < tblLaporan->columnCount(); ++c)
            baris << kutip(tblLaporan->item(r, c)->data(Qt::UserRole).toString());
        out << baris.join(QChar(';')) << "\n";
    }
    f.close();
    QMessageBox::information(this, "Berhasil", "Laporan disimpan:\n" + path);
}

void MainWindow::simpanPdfLaporan()
{
    if (tblLaporan->rowCount() == 0) {
        QMessageBox::information(this, "Info", "Tidak ada data untuk dicetak.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, "Simpan Laporan PDF", "laporan.pdf",
                                                      "PDF (*.pdf)");
    if (path.isEmpty())
        return;

    QString html = "<h2>" + NAMA_TOKO.toHtmlEscaped() + "</h2>";
    html += "<h3>" + m_judulLaporan.toHtmlEscaped() + "</h3>";
    html += QString("<p>Jumlah transaksi: <b>%1</b> &nbsp;|&nbsp; Item terjual: <b>%2</b> "
                    "&nbsp;|&nbsp; Total pemasukan: <b>%3</b></p>")
                .arg(lblLapTrx->text(), lblLapItem->text(), lblLapTotal->text().toHtmlEscaped());

    html += "<table border='1' cellspacing='0' cellpadding='5' width='100%'><tr bgcolor='#1976d2'>";
    for (int c = 0; c < tblLaporan->columnCount(); ++c)
        html += "<th><font color='white'>"
                + tblLaporan->horizontalHeaderItem(c)->text().toHtmlEscaped() + "</font></th>";
    html += "</tr>";

    for (int r = 0; r < tblLaporan->rowCount(); ++r) {
        html += "<tr>";
        for (int c = 0; c < tblLaporan->columnCount(); ++c) {
            const QTableWidgetItem *it = tblLaporan->item(r, c);
            const bool kanan = (int(it->textAlignment()) & int(Qt::AlignRight)) != 0;
            html += QString("<td align='%1'>%2</td>")
                        .arg(QString(kanan ? "right" : "left"), it->text().toHtmlEscaped());
        }
        html += "</tr>";
    }
    html += "</table>";

    QTextDocument doc;
    doc.setHtml(html);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
    doc.print(&printer);

    QMessageBox::information(this, "Berhasil", "Laporan disimpan:\n" + path);
}

// =================================================================== STRUK

QString MainWindow::buatTeksStruk(const QString &noStruk, const QString &waktu,
                                  qlonglong bayar) const
{
    const int W = LEBAR_STRUK;
    const QString garis(W, '-');
    const QDateTime dt = QDateTime::fromString(waktu, "yyyy-MM-dd HH:mm:ss");

    QString s;
    s += tengah(NAMA_TOKO, W) + "\n";
    for (const QString &baris : bungkus(ALAMAT_TOKO, W))
        s += tengah(baris, W) + "\n";
    s += tengah(TELP_TOKO, W) + "\n";
    s += garis + "\n";
    const QString tglStruk = dt.toString("dd.MM.yy-HH:mm");
    if (int(tglStruk.length()) + 1 + int(NAMA_KASIR.length()) <= W) {
        s += kiriKanan(tglStruk, NAMA_KASIR, W) + "\n";
    } else {
        s += tglStruk + "\n";
        s += kiriKanan(QString(), NAMA_KASIR, W) + "\n"; // nama kasir rata kanan di baris sendiri
    }
    s += "No. Struk : " + noStruk + "\n";
    s += garis + "\n";

    int jumlahItem = 0;
    for (int i = 0; i < tblKeranjang->rowCount(); ++i) {
        const QString nama = tblKeranjang->item(i, 1)->text().toUpper().left(W);
        const int qty = tblKeranjang->item(i, 2)->data(Qt::UserRole).toInt();
        const qlonglong harga = tblKeranjang->item(i, 3)->data(Qt::UserRole).toLongLong();
        const qlonglong sub = tblKeranjang->item(i, 4)->data(Qt::UserRole).toLongLong();
        jumlahItem += qty;

        s += nama + "\n";
        s += kiriKanan(QString("  %1 x %2").arg(qty).arg(angka(harga)), angka(sub), W) + "\n";
    }

    s += garis + "\n";
    s += kiriKanan("TOTAL", angka(m_total), W) + "\n";
    s += kiriKanan("TUNAI", angka(bayar), W) + "\n";
    s += kiriKanan("KEMBALI", angka(bayar - m_total), W) + "\n";
    s += garis + "\n";
    s += QString("JUMLAH ITEM : %1\n").arg(jumlahItem);
    s += "\n";
    s += tengah("TERIMA KASIH", W) + "\n";
    s += tengah("SELAMAT BERBELANJA KEMBALI", W) + "\n";
    return s;
}

void MainWindow::tampilkanStruk(const QString &teks)
{
    QDialog dlg(this);
    dlg.setWindowTitle("Struk Belanja");
    // Latar abu-abu muda supaya struk terlihat seperti kertas di tengah jendela
    dlg.setStyleSheet(QString::fromUtf8(STYLE_STRUK) + "QDialog { background: #f3f4f6; }");

    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(24, 24, 24, 18);
    lay->setSpacing(16);

    QFont mono("Courier New", 10);
    mono.setStyleHint(QFont::Monospace);
    const QFontMetrics fm(mono);

    // Ukuran "kertas" dihitung dari isi struk, jadi pas dan tidak ada sisa ruang kosong
    const int margin = 16; // jarak teks ke tepi kertas
    const int jumlahBaris = int(teks.count('\n')) + 1;
    const int lebarTeks = fm.horizontalAdvance(QString(LEBAR_STRUK, '0'));
    const int tinggiMaks = 600;
    int tinggi = jumlahBaris * fm.lineSpacing() + 2 * margin + 6;
    const bool perluScroll = tinggi > tinggiMaks;
    tinggi = qMin(tinggi, tinggiMaks);

    auto *view = new QPlainTextEdit;
    view->setReadOnly(true);
    view->setLineWrapMode(QPlainTextEdit::NoWrap);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // Stylesheet sendiri supaya font monospace tidak tertimpa tema aplikasi
    view->setStyleSheet("QPlainTextEdit { font-family: 'Courier New', monospace; "
                        "font-size: 10pt; background: white; color: black; "
                        "border: 1px solid #d1d5db; }");
    view->document()->setDocumentMargin(margin);
    view->setPlainText(teks);

    const int lebar = lebarTeks + 2 * margin + 4
                      + (perluScroll ? view->style()->pixelMetric(QStyle::PM_ScrollBarExtent) : 0);
    view->setFixedSize(lebar, tinggi);
    lay->addWidget(view, 0, Qt::AlignHCenter); // struk di tengah jendela

    auto *baris = new QHBoxLayout;
    auto *btnCetak = buatTombol("Cetak");
    auto *btnPdf = buatTombol("Simpan PDF");
    auto *btnTutup = buatTombol("Tutup", "utama");
    btnTutup->setDefault(true);
    baris->addStretch();
    baris->addWidget(btnCetak);
    baris->addWidget(btnPdf);
    baris->addWidget(btnTutup);
    baris->addStretch(); // tombol juga di tengah
    lay->addLayout(baris);

    // Font untuk cetak dibuat kecil supaya muat di kertas struk
    QFont fontCetak = mono;
    fontCetak.setPointSize(7);

    connect(btnCetak, &QPushButton::clicked, &dlg, [&]() {
        QPrinter printer(QPrinter::HighResolution);
        QPrintDialog pd(&printer, &dlg);
        if (pd.exec() == QDialog::Accepted)
            cetakKePrinter(printer, teks, fontCetak);
    });

    connect(btnPdf, &QPushButton::clicked, &dlg, [&]() {
        const QString nama = "struk_"
                             + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".pdf";
        const QString path = QFileDialog::getSaveFileName(&dlg, "Simpan Struk", nama,
                                                          "PDF (*.pdf)");
        if (path.isEmpty())
            return;
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(path);
        printer.setPageSize(QPageSize(QSizeF(LEBAR_STRUK <= 32 ? 58 : 80, 200),
                                      QPageSize::Millimeter, "Struk"));
        printer.setPageMargins(QMarginsF(3, 3, 3, 3), QPageLayout::Millimeter);
        cetakKePrinter(printer, teks, fontCetak);
        QMessageBox::information(&dlg, "Berhasil", "Struk disimpan:\n" + path);
    });

    connect(btnTutup, &QPushButton::clicked, &dlg, &QDialog::accept);

    dlg.exec();
}