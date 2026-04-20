#ifndef CONFIGMODEL_H
#define CONFIGMODEL_H

#include <QAbstractItemModel>
#include <QXmlStreamReader>
#include <QFile>
#include <QDebug>

// Tree Node Structure
struct ConfigNode {
    QString name;
    QVariant value;
    QStringList options; // From XSD
    ConfigNode *parent = nullptr;
    QList<ConfigNode*> children;

    ConfigNode(const QString &name, const QVariant &val, ConfigNode *parent = nullptr)
        : name(name), value(val), parent(parent) {}

    ~ConfigNode() { qDeleteAll(children); }
};

class ConfigModel : public QAbstractItemModel {
    Q_OBJECT

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        ValueRole,
        OptionsRole,
        TypeRole // "text", "list", "bool"
    };

    explicit ConfigModel(QObject *parent = nullptr);
    ~ConfigModel();

    // QAbstractItemModel Interface
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    Q_INVOKABLE QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Q_INVOKABLE bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QHash<int, QByteArray> roleNames() const override;

    // IO Functions
    Q_INVOKABLE void loadConfiguration(const QString &xmlPath, const QString &xsdPath);

private:
    ConfigNode *rootNode;
    QMap<QString, QStringList> m_xsdSchema; // Stores valid values for keys

    void parseXsd(const QString &path);
    void parseXml(const QString &path);
    void parseXmlRecursive(QXmlStreamReader &reader, ConfigNode *parent);
    void dumpTreeRecursive(const ConfigNode* rootNode);
};

#endif // CONFIGMODEL_H
