import QtQuick 2.12
import QtQuick.Controls 2.12     // For modern editors (ComboBox, TextField)
import QtQuick.Controls 1.4 as Legacy  // For the TreeView component
import QtQuick.Layouts 1.12
import com.example 1.0

ApplicationWindow {
    visible: true
    width: 800
    height: 600
    title: "Qt 5.12 Dynamic Config Editor"

    // 1. Initialize Backend
    ConfigModel {
        id: configModel
    }

    Component.onCompleted: {
        // configModel.loadConfiguration("config.xml", "schema.xsd")
    }

    header: ToolBar {
        RowLayout {
            ToolButton {
                text: "Load XML"
                onClicked: configModel.loadConfiguration("app_config.xml", "app_config.xsd")
            }
        }
    }

    // 2. The Qt 5.12 TreeView (Legacy Controls)
    Legacy.TreeView {
        id: treeView
        anchors.fill: parent
        model: configModel

        // --- 1. THE FIX: Increase Row Height ---
        // The rowDelegate controls the geometry of the row background.
        // Setting 'height' here forces the row to expand.
        rowDelegate: Rectangle {
            height: 40  // Increased to fit ComboBox (Default is usually ~20-25px)

            // Optional: Add alternating row colors for readability
            color: styleData.selected ? "#3399ff" :
                                        (styleData.row % 2 == 0 ? "#ffffff" : "#f7f7f7")
        }

        // In Qt 5, we cannot rely on automatic role injection in TreeView delegates.
        // We define constants matching the C++ enum integers (Qt::UserRole = 256)
        readonly property int roleValue: 256 + 2   // ValueRole
        readonly property int roleOptions: 256 + 3 // OptionsRole
        readonly property int roleType: 256 + 4    // TypeRole

        // --- Column 1: The Key (Read-only) ---
        Legacy.TableViewColumn {
            role: "cfgName"
            title: "Setting"
            width: 250
        }

        // --- Column 2: The Value (Dynamic Editor) ---
        Legacy.TableViewColumn {
            role: "cfgValue" // Sets styleData.value
            title: "Value"
            width: 400

            // The Delegate handles the logic of which editor to show
            delegate: Loader {
                id: editorLoader
                anchors.fill: parent

                
                // Fetch the data type for this specific row
                // Note: We use the 'treeView' scope properties to get role IDs
                property var modelIndex: styleData.index
                property string currValue: configModel.data(modelIndex, treeView.roleValue)
                property string cfgType: configModel.data(modelIndex, treeView.roleType)
                property var cfgOptions: configModel.data(modelIndex, treeView.roleOptions)
                
                // Select component based on type
                sourceComponent: {
                    if (cfgType === "list") return comboComponent;
                    if (cfgType === "text") return textComponent;
                    return null; // Group nodes (empty) get no editor
                }

                // --- Editor Components (Defined Inline for Access) ---

                // A. ComboBox for Lists
                Component {
                    id: comboComponent
                    ComboBox {
                        anchors.fill: parent
                        model: editorLoader.cfgOptions // Bind to outer loader property
                        
                        // 2. THE FIX: Use JS Array.indexOf directly on the source data
                        // We add a safety check for undefined to prevent errors
                        currentIndex: (editorLoader.cfgOptions && editorLoader.currValue)
                                      ? editorLoader.cfgOptions.indexOf(editorLoader.currValue)
                                      : -1
                        // currentValue: editorLoader.currentValue

                        // Save on change
                        onActivated: {
                            configModel.setData(editorLoader.modelIndex, currentText, treeView.roleValue)
                        }
                    }
                }

                // B. TextField for Strings
                Component {
                    id: textComponent
                    TextField {
                        anchors.fill: parent
                        text: styleData.value
                        
                        // Remove background for cleaner table look
                        background: Rectangle { color: "transparent" }
                        
                        // Save on finish
                        onEditingFinished: {
                            configModel.setData(editorLoader.modelIndex, text, treeView.roleValue)
                        }
                    }
                }
            }
        }
    }
}
