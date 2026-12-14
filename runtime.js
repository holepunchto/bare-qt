require.asset = require('require-asset')

const prebuilds = {}

exports.prebuilds = prebuilds

exports.harness = {
  darwin: require.resolve('./harness'),
  ios: require.resolve('./harness'),
  linux: require.resolve('./harness'),
  win32: require.resolve('./harness')
}

exports.platforms = {
  darwin: { minimumVersion: '14.4' },
  ios: { minimumVersion: '18.0' }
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

prebuilds['ios-arm64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-ios-arm64/runtime', __filename),
    dependencies: []
  }
}

prebuilds['ios-arm64-simulator'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-ios-arm64-simulator/runtime', __filename),
    dependencies: []
  }
}

prebuilds['linux-arm64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-linux-arm64/runtime', __filename),
    dependencies: []
  }
}

prebuilds['linux-x64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-linux-x64/runtime', __filename),
    dependencies: []
  }
}

prebuilds['win32-arm64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-win32-arm64/runtime', __filename),
    dependencies: []
  }
}

prebuilds['win32-x64'] = () => {
  return {
    type: 'executable',
    path: require.asset('bare-qt-win32-x64/runtime', __filename),
    dependencies: []
  }
}
