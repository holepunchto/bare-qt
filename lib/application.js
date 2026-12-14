const binding = require('../binding')

module.exports = class Application {
  static get quitOnLastWindowClosed() {
    return binding.applicationGetQuitOnLastWindowClosed()
  }

  static set quitOnLastWindowClosed(value) {
    binding.applicationSetQuitOnLastWindowClosed(value)
  }

  static quit() {
    binding.applicationQuit()
  }
}
