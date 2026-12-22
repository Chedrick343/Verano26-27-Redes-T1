from flask import Flask, jsonify, request
from flask_cors import CORS
import os
app = Flask(__name__)
CORS(app)
HOSTNAME = os.environ.get("HOST", "localhost")
ENV = os.environ.get("BOSS", "Turing")
@app.route("/hola", methods=['GET'])
def hola():
    name = request.args.get("name", "Anónimo")
    mensaje = f"Hola {name} desde {HOSTNAME} dice {ENV}"
    return jsonify({"mensaje": mensaje})

if __name__ == "__main__":
    app.run(debug=True, host="0.0.0.0", port=int(os.environ.get("PORT",
    8080)))