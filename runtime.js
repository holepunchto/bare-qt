require.asset = require('require-asset')

const prebuilds = {}

exports.prebuilds = prebuilds

exports.harness = {
  darwin: require.resolve('./harness')
}

exports.platforms = {
  darwin: { minimumVersion: '14.4' }
}

prebuilds['darwin-arm64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-darwin-arm64/runtime', __filename),
    dependencies: []
  }
}

prebuilds['darwin-x64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-darwin-x64/runtime', __filename),
    dependencies: []
  }
}
