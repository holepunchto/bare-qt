const binding = require('../binding')

module.exports = class Engine {
  constructor() {
    this._engine = binding.engineCreate()
  }

  load(source, opts = {}) {
    const { url = '' } = opts

    return binding.engineLoad(this._engine._handle, source, url)
  }

  destroy() {
    binding.engineDestroy(this._engine._handle)
  }
}
