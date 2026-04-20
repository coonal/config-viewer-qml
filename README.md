# Dynamic XML Configuration Editor

A robust, generic configuration editor built with Qt 5.12 C++ and QML. It parses arbitrary XML files with deep nesting and uses XSD schemas to dynamically generate the appropriate UI controls (ComboBoxes for enumerations, TextFields for free text).
________________________________________
Features
• Universal XML Parsing: Reads deep nested hierarchies without hardcoded paths.
• XSD Constraint Support: Automatically detects <xs:enumeration> in XSD files and renders a ComboBox instead of a text input.
• Hybrid UI Architecture: Combines the structural power of Qt 5's Legacy TreeView with the modern look and feel of QtQuick.Controls 2.
• Real-time Editing: Updates the underlying C++ model immediately upon user interaction.
• Visual Feedback: Custom row styling, alternating colors, and focus states.
________________________________________
Prerequisites
• Qt Framework: Version 5.12 or higher (Tested on 5.12 LTS and 5.15 LTS).
• Compiler: C++11 compatible compiler (MSVC 2017+, GCC, or Clang).
• Build System: qmake (default) or CMake.
________________________________________
Project Structure

```text
├── ConfigModel.h       # Header: Custom QAbstractItemModel
├── ConfigModel.cpp     # Impl: XML/XSD Recursive Parsers
├── main.cpp            # Entry: Registers C++ types to QML
├── main.qml            # UI: Legacy TreeView + Modern Delegates
├── app_config.xml      # Sample Configuration Data
└── app_schema.xsd      # Sample Schema (Constraints)

```
________________________________________
Build & Run

Option A: Qt Creator
1. Open YourProject.pro.
2. Press Ctrl+R (Run).
Option B: Command Line

```bash
mkdir build && cd build
qmake ../YourProject.pro
make  # or nmake (Windows)
./YourProject
```

________________________________________
Usage

1. Launch the Application.
2. Click "Load XML" in the toolbar (currently hardcoded to load the sample files in the root directory).
3. Edit Values:
   1. Text Fields: Click the value cell to edit. Press Enter or click away to save.
   2. Dropdowns: If a value has options defined in the XSD, a Dropdown appears. Select a new option to save.
________________________________________
Data Format Specs

1. Configuration (XML)
The application accepts any nested XML structure.
```xml
<Configuration>
    <Network>
        <IPAddress>192.168.1.50</IPAddress>
        <Protocol>HTTP</Protocol> <!-- Will become a ComboBox -->
    </Network>
</Configuration>
```

1. Schema (XSD)
To trigger a ComboBox, define an xs:simpleType with xs:enumeration inside the element definition.

```xml
<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema">
    <!-- Matches <Protocol> tag in XML -->
    <xs:element name="Protocol">
        <xs:simpleType>
            <xs:restriction base="xs:string">
                <xs:enumeration value="HTTP"/>
                <xs:enumeration value="HTTPS"/>
                <xs:enumeration value="FTP"/>
            </xs:restriction>
        </xs:simpleType>
    </xs:element>
</xs:schema>
```

________________________________________

## Technical Architecture (Qt 5.12 Implementation)

This project solves a specific limitation in Qt 5 where the modern TreeView did not exist yet.
1. The C++ Backend (ConfigModel)
• Inheritance: QAbstractItemModel.
• Parsing: Uses QXmlStreamReader. Custom logic handles the Characters token to ensure leaf node text is captured correctly.
• Q_INVOKABLE: The data() method is exposed to QML to allow the delegate Loader to query metadata (Type/Options) efficiently.
2. The QML Frontend (Main.qml)
• Legacy Container: Uses QtQuick.Controls 1.4 (TreeView) because it is the only component in Qt 5 capable of rendering a C++ hierarchical model.
• Modern Delegates: Uses QtQuick.Controls 2.12 (TextField, ComboBox) inside the cells for a modern touch-friendly experience.
• Bridge Logic:
• Uses a Loader to dynamically swap components.
• Fixes the indexOfValue bug by using native JS Array.indexOf().
• Uses QtQuick.Controls.Styles 1.4 to enforce a custom row height (40px) accommodating modern inputs.
________________________________________

## Troubleshooting

### Problem Solution

- Blank Value Column Ensure data() in ConfigModel.h has Q_INVOKABLE. Ensure your XML actually has text content inside the tags.
- Tiny Rows Ensure QtQuick.Controls.Styles 1.4 is imported and rowDelegate height is set to 40.
- Dropdown not saving The model updates on onActivated. Ensure focus is cleared (forceActiveFocus) after selection.

