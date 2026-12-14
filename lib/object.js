const EventEmitter = require('bare-events')
const binding = require('../binding')

module.exports = exports = class QtObject extends EventEmitter {
  constructor(handle) {
    super()

    this._handle = handle
    this._connections = new Map()
  }

  get className() {
    return binding.objectClassName(this._handle)
  }

  find(name) {
    return binding.objectFind(this._handle, name)
  }

  get(name) {
    return binding.objectGet(this._handle, name)
  }

  set(name, value) {
    binding.objectSet(this._handle, name, value)
    return this
  }

  call(name, ...args) {
    return binding.objectInvoke(this._handle, name, args)
  }

  // A signal is only connected while something listens to it. Both hooks run
  // while the listener is not in the list.
  _newListener(name) {
    if (typeof name !== 'string' || this.listenerCount(name) !== 0) return

    const connection = binding.objectConnect(this._handle, name, (...args) => {
      this.emit(name, ...args)
    })

    this._connections.set(name, connection)
  }

  _removeListener(name) {
    if (typeof name !== 'string' || this.listenerCount(name) !== 0) return

    const connection = this._connections.get(name)

    if (connection === undefined) return

    this._connections.delete(name)

    binding.objectDisconnect(connection)
  }
}

binding.init(exports)
