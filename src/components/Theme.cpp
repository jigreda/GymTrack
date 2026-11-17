#include "Theme.h"

#include <QFile>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSvgRenderer>
#include <QTableWidget>

namespace gymtrack {
namespace theme {

namespace color {
QColor background() { return QColor(QStringLiteral("#0B0D12")); }
QColor sidebar()    { return QColor(QStringLiteral("#11131B")); }
QColor card()       { return QColor(QStringLiteral("#191C26")); }
QColor panel()      { return QColor(QStringLiteral("#20242F")); }
QColor red()        { return QColor(QStringLiteral("#EF233C")); }
QColor brightRed()  { return QColor(QStringLiteral("#FF3048")); }
QColor orange()     { return QColor(QStringLiteral("#FF781F")); }
QColor text()       { return QColor(QStringLiteral("#F5F5F7")); }
QColor muted()      { return QColor(QStringLiteral("#9CA3AF")); }
QColor border()     { return QColor(QStringLiteral("#303440")); }
} // namespace color

QString styleSheet()
{
    QFile file(QStringLiteral(":/styles/theme.qss"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

QIcon icon(const QString &key, const QColor &tint, int size)
{
    if (key.isEmpty() || size <= 0) {
        return {};
    }

    const int scale = 2; // Renderizado a doble resolución para iconos nítidos.
    const QSize pixelSize(size * scale, size * scale);

    QSvgRenderer renderer(QStringLiteral(":/icons/%1.svg").arg(key));
    if (!renderer.isValid()) {
        return {};
    }

    QImage image(pixelSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    renderer.render(&painter, QRectF(QPointF(0, 0), pixelSize));
    painter.end();

    QPainter tintPainter(&image);
    tintPainter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    tintPainter.fillRect(image.rect(), tint);
    tintPainter.end();

    QPixmap normal = QPixmap::fromImage(image);
    normal.setDevicePixelRatio(scale);

    QImage disabledImage = image.copy();
    QPainter disabledPainter(&disabledImage);
    disabledPainter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    disabledPainter.fillRect(disabledImage.rect(), QColor(QStringLiteral("#4B5160")));
    disabledPainter.end();

    QPixmap disabled = QPixmap::fromImage(disabledImage);
    disabled.setDevicePixelRatio(scale);

    QIcon result;
    result.addPixmap(normal, QIcon::Normal, QIcon::Off);
    result.addPixmap(disabled, QIcon::Disabled, QIcon::Off);
    return result;
}

void applyShadow(QWidget *target, int blurRadius, int verticalOffset, const QColor &color)
{
    if (!target) {
        return;
    }

    auto *effect = new QGraphicsDropShadowEffect(target);
    effect->setBlurRadius(blurRadius);
    effect->setOffset(0, verticalOffset);
    effect->setColor(color);
    target->setGraphicsEffect(effect);
}

void showDemoNotice(QWidget *parent, const QString &message, const QString &title)
{
    QMessageBox notice(parent);
    notice.setWindowTitle(title);
    notice.setText(message);
    notice.setIcon(QMessageBox::Information);
    notice.setStandardButtons(QMessageBox::Ok);
    notice.setDefaultButton(QMessageBox::Ok);
    notice.exec();
}

void configureTable(QTableWidget *table, const QStringList &headers, int rowHeight)
{
    if (!table) {
        return;
    }

    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->setShowGrid(true);
    table->setMouseTracking(true);

    QHeaderView *header = table->horizontalHeader();
    header->setHighlightSections(false);
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setMinimumSectionSize(64);

    const int actionsColumn = headers.indexOf(QStringLiteral("Acciones"));
    if (actionsColumn >= 0) {
        header->setSectionResizeMode(actionsColumn, QHeaderView::Fixed);
        table->setColumnWidth(actionsColumn, 96);
    }

    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(rowHeight);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
}

QPushButton *actionButton(const QString &iconKey, const QString &tooltip, QWidget *parent)
{
    auto *button = new QPushButton(parent);
    button->setObjectName(QStringLiteral("tableActionButton"));
    button->setIcon(icon(iconKey, QColor(QStringLiteral("#FF8A9A")), 16));
    button->setIconSize(QSize(16, 16));
    button->setToolTip(tooltip);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedSize(QSize(30, 30));
    return button;
}

TableActions makeTableActions(QWidget *parent)
{
    auto *container = new QWidget(parent);
    container->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(2);
    layout->setAlignment(Qt::AlignCenter);

    auto *edit = actionButton(QStringLiteral("edit"), QStringLiteral("Editar (demo)"), container);
    auto *remove = actionButton(QStringLiteral("trash"), QStringLiteral("Eliminar (demo)"), container);

    layout->addWidget(edit);
    layout->addWidget(remove);
    return TableActions{container, edit, remove};
}

QLabel *demoBadge(QWidget *parent)
{
    auto *badge = new QLabel(QStringLiteral("DEMO"), parent);
    badge->setObjectName(QStringLiteral("demoBadge"));
    badge->setAlignment(Qt::AlignCenter);
    badge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return badge;
}

QFrame *divider(QWidget *parent)
{
    auto *line = new QFrame(parent);
    line->setObjectName(QStringLiteral("divider"));
    line->setFrameShape(QFrame::NoFrame);
    line->setFixedHeight(1);
    return line;
}

} // namespace theme
} // namespace gymtrack
