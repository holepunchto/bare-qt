import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
  visible: true
  width: 400
  height: 300
  title: "Hello from Bare"

  signal greeted(string name)

  function greeting(name) {
    return "Hello, " + name + "!"
  }

  ColumnLayout {
    anchors.centerIn: parent
    spacing: 12

    Label {
      objectName: "label"
      text: "Not clicked yet"
      Layout.alignment: Qt.AlignHCenter
    }

    TextField {
      objectName: "name"
      placeholderText: "Your name"
      Layout.preferredWidth: 200
    }

    Button {
      objectName: "button"
      text: "Click me"
      Layout.alignment: Qt.AlignHCenter
    }
  }
}
