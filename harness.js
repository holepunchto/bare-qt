const Application = require('./lib/application')

// A test case closing its window must not take the app down with it.
Application.quitOnLastWindowClosed = false
