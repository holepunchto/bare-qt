const { Engine } = require('..')

exports.load = function load(t, source) {
  const engine = new Engine()

  t.teardown(() => engine.destroy())

  return engine.load(source)
}

exports.code = function code(fn) {
  try {
    fn()
  } catch (err) {
    return err.code
  }

  return null
}
