const { name, version } = require('./package')

module.exports = new Bare.Addon(new URL(`builtin:${name}@${version}`)).exports
