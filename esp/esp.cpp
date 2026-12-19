#include "esp.h"
#include "../core/cs2_core.h"

#include <iostream>

#include <QAbstractListModel>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariant>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace cheatcs::esp
{
namespace
{

bool worldToScreen(const core::Vec3 &pos,
                   const std::array<float, 16> &matrix,
                   float screenWidth,
                   float screenHeight,
                   float &outX,
                   float &outY)
{
    const float clipX = pos.x * matrix[0] + pos.y * matrix[1] + pos.z * matrix[2] + matrix[3];
    const float clipY = pos.x * matrix[4] + pos.y * matrix[5] + pos.z * matrix[6] + matrix[7];
    const float clipW = pos.x * matrix[12] + pos.y * matrix[13] + pos.z * matrix[14] + matrix[15];

    if (clipW <= 0.001f || !std::isfinite(clipW))
        return false;

    const float ndcX = clipX / clipW;
    const float ndcY = clipY / clipW;

    if (!std::isfinite(ndcX) || !std::isfinite(ndcY))
        return false;

    outX = (screenWidth * 0.5f) * (ndcX + 1.0f);
    outY = (screenHeight * 0.5f) * (1.0f - ndcY);
    return true;
}

class EspModel final : public QAbstractListModel
{
public:
    enum Role
    {
        SxRole = Qt::UserRole + 1,
        SyRole,
        BwRole,
        BhRole,
        HpRole,
        BoxColorRole,
        DrawRole,
    };

    explicit EspModel(QObject *parent = nullptr)
        : QAbstractListModel(parent)
    {
    }

    void setOverlay(QObject *overlay)
    {
        overlay_ = overlay;
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(boxes_.size());
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() < 0 ||
            index.row() >= static_cast<int>(boxes_.size()))
            return {};

        const Box &box = boxes_[static_cast<size_t>(index.row())];

        switch (role)
        {
        case SxRole: return box.x;
        case SyRole: return box.y;
        case BwRole: return box.width;
        case BhRole: return box.height;
        case HpRole: return box.health;
        case BoxColorRole: return box.boxColor;
        case DrawRole: return box.draw;
        default: return {};
        }
    }

    QHash<int, QByteArray> roleNames() const override
    {
        QHash<int, QByteArray> roles;
        roles[SxRole] = QByteArrayLiteral("sx");
        roles[SyRole] = QByteArrayLiteral("sy");
        roles[BwRole] = QByteArrayLiteral("bw");
        roles[BhRole] = QByteArrayLiteral("bh");
        roles[HpRole] = QByteArrayLiteral("hp");
        roles[BoxColorRole] = QByteArrayLiteral("teamColor");
        roles[DrawRole] = QByteArrayLiteral("draw");
        return roles;
    }

    void refresh()
    {
        std::vector<Box> next;

        const float width = overlay_ ? overlay_->property("width").toFloat() : 0.0f;
        const float height = overlay_ ? overlay_->property("height").toFloat() : 0.0f;

        const core::ScanResult scan = core_.scanPlayers();

        if (scan.error.empty() && width > 0.0f && height > 0.0f)
        {
            next.reserve(scan.players.size());

            for (const core::Player &player : scan.players)
            {
                Box box{};
                box.id = player.pawnId;
                box.health = static_cast<float>(player.health);
                box.draw = false;

                if (player.health > 0)
                {
                    core::Vec3 head = player.position;
                    head.z += 72.0f;

                    float feetX = 0.0f;
                    float feetY = 0.0f;
                    float headX = 0.0f;
                    float headY = 0.0f;

                    if (worldToScreen(player.position, scan.viewMatrix,
                                      width, height, feetX, feetY) &&
                        worldToScreen(head, scan.viewMatrix,
                                      width, height, headX, headY))
                    {
                        const float boxHeight = feetY - headY;

                        if (boxHeight > 1.0f)
                        {
                            const float boxWidth = boxHeight * 0.45f;
                            box.x = headX - boxWidth * 0.5f;
                            box.y = headY;
                            box.width = boxWidth;
                            box.height = boxHeight;
                            box.draw = true;
                            box.boxColor = player.team == 3 ? "blue" : "orange";
                        }

                    }
                }

                next.push_back(box);
            }
        }

        bool sameRows = next.size() == boxes_.size();
        if (sameRows)
        {
            for (size_t i = 0; i < next.size(); ++i)
            {
                if (next[i].id != boxes_[i].id)
                {
                    sameRows = false;
                    break;
                }
            }
        }

        if (!sameRows)
        {
            beginResetModel();
            boxes_ = std::move(next);
            endResetModel();
            return;
        }

        boxes_ = std::move(next);
        if (!boxes_.empty())
        {
            emit dataChanged(index(0, 0),
                             index(static_cast<int>(boxes_.size()) - 1, 0),
                             {SxRole, SyRole, BwRole, BhRole, HpRole, BoxColorRole, DrawRole});
        }
    }

private:
    struct Box
    {
        uint32_t id = 0;
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        float health = 0.0f;
        QString boxColor;
        bool draw = false;
    };

    core::CS2Core core_;
    std::vector<Box> boxes_;
    QObject *overlay_ = nullptr;
};

} // namespace

int runESP(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QString qmlPath = QCoreApplication::applicationDirPath() + QStringLiteral("/esp/esp.qml");
    if (!QFile::exists(qmlPath))
        qmlPath = QStringLiteral("esp/esp.qml");

    QQmlApplicationEngine engine;

    const QString localQmlPath =
        QDir::homePath() + QStringLiteral("/.local/qt6-devel/usr/lib64/qt6/qml");
    if (QDir(localQmlPath).exists())
        engine.addImportPath(localQmlPath);

    EspModel model;
    engine.rootContext()->setContextProperty(QStringLiteral("espModel"), &model);

    engine.load(QUrl::fromLocalFile(qmlPath));

    if (engine.rootObjects().isEmpty())
        return 1;

    model.setOverlay(engine.rootObjects().constFirst());

    QTimer timer;
    timer.setTimerType(Qt::PreciseTimer);
    QObject::connect(&timer, &QTimer::timeout, &model, [&model]() {
        model.refresh();
    });
    timer.start(16);

    return app.exec();
}

} // namespace cheatcs::esp
