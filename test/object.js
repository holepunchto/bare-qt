const { test } = require('bare-tap')
const { load, code } = require('./helpers')

test('reads and writes properties', (t) => {
  const root = load(t, 'import QtQuick\nItem { property string label: "a"; width: 10 }')

  t.equal(root.get('label'), 'a')
  t.equal(root.get('width'), 10)

  root.set('label', 'b').set('width', 20)

  t.equal(root.get('label'), 'b')
  t.equal(root.get('width'), 20)
})

test('converts values in both directions', (t) => {
  const root = load(
    t,
    `import QtQuick
Item {
  property var value
  property bool flag
  property rect area: Qt.rect(1, 2, 3, 4)
  property Item child: Item { objectName: "child" }
}`
  )

  for (const value of [42, 1.5, 'text', true, [1, 'two', false], { a: 1, b: ['c'] }]) {
    root.set('value', value)
    t.deepStrictEqual(root.get('value'), value, JSON.stringify(value))
  }

  root.set('flag', true)
  t.equal(root.get('flag'), true)

  t.deepStrictEqual(root.get('area'), { x: 1, y: 2, width: 3, height: 4 })

  t.ok(root.get('child') === root.find('child'), 'object reference')

  root.set('child', null)
  t.equal(root.get('child'), null, 'null object reference')
})

test('keeps one wrapper per object', (t) => {
  const root = load(t, 'import QtQuick\nItem { Item { objectName: "child" } }')

  const child = root.find('child')

  t.ok(child !== null)
  t.ok(root.find('child') === child)
  t.equal(root.find('missing'), null)
})

test('calls functions', (t) => {
  const root = load(t, 'import QtQuick\nItem { function add(a, b) { return a + b } }')

  t.equal(root.call('add', 2, 3), 5)
  t.equal(root.call('add', 'a', 'b'), 'ab')
})

test('delivers signals while they have listeners', (t) => {
  const root = load(
    t,
    'import QtQuick\nItem { signal greeted(string name, int times); function greet() { greeted("qml", 2) } }'
  )

  const received = []
  const listener = (...args) => received.push(args)

  root.on('greeted', listener)

  root.call('greet')
  root.call('greeted', 'js', 3)

  root.off('greeted', listener)

  root.call('greet')

  t.deepStrictEqual(received, [
    ['qml', 2],
    ['js', 3]
  ])
})

test('drives Qt Quick Controls', (t) => {
  const root = load(t, 'import QtQuick\nimport QtQuick.Controls\nButton { text: "Press" }')

  let clicks = 0

  root.on('clicked', () => clicks++)
  root.call('click')

  t.equal(clicks, 1)
  t.equal(root.get('text'), 'Press')
})

test('rejects unknown members and invalid values', (t) => {
  const root = load(
    t,
    'import QtQuick\nItem { width: 10; function half(n: real): real { return n / 2 } }'
  )

  t.equal(
    code(() => root.get('missing')),
    'UNKNOWN_PROPERTY'
  )
  t.equal(
    code(() => root.set('missing', 1)),
    'UNKNOWN_PROPERTY'
  )
  t.equal(
    code(() => root.set('width', 'wide')),
    'INVALID_PROPERTY_VALUE'
  )
  t.equal(root.get('width'), 10, 'not written')
  t.equal(
    code(() => root.call('missing')),
    'UNKNOWN_METHOD'
  )
  t.equal(
    code(() => root.call('half', 'some')),
    'INVALID_ARGUMENT'
  )
  t.equal(root.call('half', 3), 1.5)
  t.equal(
    code(() => root.on('missing', () => {})),
    'UNKNOWN_SIGNAL'
  )
})
