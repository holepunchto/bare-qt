const { Engine } = require('bare-qt')

const engine = new Engine()

const window = engine.load(require('./main.qml', { with: { type: 'text' } }))

const label = window.find('label')
const name = window.find('name')
const button = window.find('button')

let clicks = 0

button.on('clicked', () => {
  const greeting = window.call('greeting', name.get('text') || 'stranger')

  label.set('text', `${greeting} Clicked ${++clicks} times`)
})

const timer = setInterval(() => {
  window.set('title', `Hello from Bare - ${new Date().toLocaleTimeString()}`)
}, 1000)

window.on('closing', () => clearInterval(timer))
