const path = require('path');

module.exports = {
  entry: './web/client.bc.js',
  output: {
    filename: 'client.bundle.js',
    path: path.resolve(__dirname, 'web'),
  },
  target: 'web',
  mode: 'production',
  resolve: {
    extensions: ['.js'],
  },
  externals: [
    // Ignore node: imports - return empty object at runtime
    function({ request }, callback) {
      if (request && request.startsWith('node:')) {
        return callback(null, '{}');
      }
      callback();
    }
  ],
};
