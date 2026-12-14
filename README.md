# bare-qt

Qt Quick for Bare. It lets you build the user interface of a Bare app in QML and drive it from JavaScript, along with a runtime that starts Qt for you, so the same app can run on every platform Qt supports.

```
npm i bare-qt
```

## Usage

```qml
// main.qml
import QtQuick
import QtQuick.Controls

ApplicationWindow {
  visible: true
  width: 400
  height: 300
  title: "Hello"

  Button {
    objectName: "button"
    text: "Click me"
    anchors.centerIn: parent
  }
}
```

```js
// index.js
const { Engine } = require('bare-qt')

const engine = new Engine()

const window = engine.load(require('./main.qml', { with: { type: 'text' } }))

const button = window.find('button')

let clicks = 0

button.on('clicked', () => {
  button.set('text', `Clicked ${++clicks} times`)
})
```

Build the app with `bare-build` and this runtime:

```console
bare-build --runtime bare-qt/runtime --identifier com.example.Hello index.js
```

Objects created from QML are wrapped as `QtObject` instances. Any property can be read with `get()` and written with `set()`, any method, slot or QML function can be called with `call()`, and any signal can be listened to as an ordinary event. A signal is only connected while something listens to it.

## License

Apache-2.0
