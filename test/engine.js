const { test } = require('bare-tap')
const { Engine } = require('..')
const { code } = require('./helpers')

test('reports QML errors', (t) => {
  const engine = new Engine()
  t.teardown(() => engine.destroy())

  t.equal(
    code(() => engine.load('import QtQuick\nItem {')),
    'QML_ERROR'
  )
  t.equal(
    code(() => engine.load('import QtQuick\nMissing {}')),
    'QML_ERROR'
  )
})

test('destroys its objects with it', (t) => {
  const engine = new Engine()
  const root = engine.load('import QtQuick\nItem {}')

  engine.destroy()

  t.equal(
    code(() => root.get('width')),
    'OBJECT_DESTROYED'
  )
})
