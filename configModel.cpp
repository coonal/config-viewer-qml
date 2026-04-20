#include "ConfigModel.h"

ConfigModel::ConfigModel(QObject *parent) : QAbstractItemModel(parent) {
    rootNode = new ConfigNode("Root", "");
}

ConfigModel::~ConfigModel() { delete rootNode; }

// --- XSD Parsing (Simplified) ---
void ConfigModel::parseXsd(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    QXmlStreamReader reader(&file);
    QString currentElement;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement()) {
            if (reader.name() == u"element") {
                // Found a new field definition
                currentElement = reader.attributes().value("name").toString();
            } 
            else if (reader.name() == u"enumeration" && !currentElement.isEmpty()) {
                // Found a valid value for the current field
                m_xsdSchema[currentElement].append(
                    reader.attributes().value("value").toString()
                );
            }
        }
        if (reader.isEndElement() && reader.name() == u"element") {
            currentElement.clear();
        }
    }
}

// --- XML Parsing ---
void ConfigModel::loadConfiguration(const QString &xmlPath, const QString &xsdPath) {
    beginResetModel();
    delete rootNode;
    rootNode = new ConfigNode("Root", "");
    m_xsdSchema.clear();

    if (!xsdPath.isEmpty()) parseXsd(xsdPath);
    parseXml(xmlPath);
    endResetModel();
}

void ConfigModel::parseXml(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open XML:" << path;
        return;
    }

    QXmlStreamReader reader(&file);
    if (reader.readNextStartElement()) {
        parseXmlRecursive(reader, rootNode);
        dumpTreeRecursive(rootNode);
    }
}

void ConfigModel::dumpTreeRecursive(const ConfigNode* rootNode) {
  if (rootNode && !rootNode->children.isEmpty()) {
    for (const auto* node: rootNode->children) {
      qDebug() << "Node: " << node->name << node->value;
      dumpTreeRecursive(node);
    }
  }
}

void ConfigModel::parseXmlRecursive(QXmlStreamReader &reader, ConfigNode *parent) {
  // We are currently inside a StartElement (e.g., <Network>).
  // We loop until we hit the corresponding EndElement (</Network>).
  while (!reader.atEnd()) {
    reader.readNext();

    if (reader.isEndElement()) {
      // We hit </Network>. Return to the caller (parent).
      return;
    }

    if (reader.isStartElement()) {
      // Found a child tag: <IPAddress>
      QString name = reader.name().toString();
      ConfigNode *node = new ConfigNode(name, "", parent);

      // Apply XSD Options
      if (m_xsdSchema.contains(name)) {
        node->options = m_xsdSchema[name];
      }

      parent->children.append(node);

      // RECURSE: Go inside <IPAddress> to find its text or children
      parseXmlRecursive(reader, node);
    }
    else if (reader.isCharacters() && !reader.isWhitespace()) {
      // Found Text: "192.168.1.1"
      // This text belongs to the 'parent' because we are inside the loop
      // processing the parent's content (e.g., inside <IPAddress> loop).
      parent->value = reader.text().toString();
    }
  }
}

// --- Model Implementation ---

QModelIndex ConfigModel::index(int row, int column, const QModelIndex &parent) const {
    if (!hasIndex(row, column, parent)) return QModelIndex();
    ConfigNode *parentNode = parent.isValid() ? static_cast<ConfigNode*>(parent.internalPointer()) : rootNode;
    return createIndex(row, column, parentNode->children.value(row));
}

QModelIndex ConfigModel::parent(const QModelIndex &child) const {
    if (!child.isValid()) return QModelIndex();
    ConfigNode *childNode = static_cast<ConfigNode*>(child.internalPointer());
    ConfigNode *parentNode = childNode->parent;
    if (parentNode == rootNode) return QModelIndex();
    return createIndex(parentNode->parent->children.indexOf(parentNode), 0, parentNode);
}

int ConfigModel::rowCount(const QModelIndex &parent) const {
    ConfigNode *parentNode = parent.isValid() ? static_cast<ConfigNode*>(parent.internalPointer()) : rootNode;
    return parentNode->children.count();
}

int ConfigModel::columnCount(const QModelIndex &) const { return 1; }

QVariant ConfigModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) return QVariant();
    ConfigNode *node = static_cast<ConfigNode*>(index.internalPointer());

    switch (role) {
        case NameRole: return node->name;
        case ValueRole: return node->value;
        case OptionsRole: return node->options;
        case TypeRole: 
            if (!node->options.isEmpty()) return "list";
            if (node->children.isEmpty()) return "text"; 
            return "group"; // It's a container
        default: return QVariant();
    }
}

bool ConfigModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (role == ValueRole) {
        ConfigNode *node = static_cast<ConfigNode*>(index.internalPointer());
        node->value = value;
        emit dataChanged(index, index, {ValueRole});
        return true;
    }
    return false;
}

QHash<int, QByteArray> ConfigModel::roleNames() const {
    return {
        {NameRole, "cfgName"},
        {ValueRole, "cfgValue"},
        {OptionsRole, "cfgOptions"},
        {TypeRole, "cfgType"}
    };
}
