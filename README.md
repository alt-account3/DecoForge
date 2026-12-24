# GD AI Assistant

Android Geode mod prototype for Geometry Dash 2.2091.

## Online AI connection
The mod sends prompts to an HTTPS backend URL entered in the popup. The URL must end in `/chat`. The backend calls the OpenAI Responses API. The API key stays on the backend; never put it in the mod, a public repository, or the in-game URL field.

An adult/guardian should manage the provider account, secret key, hosting and any usage costs. Set `OPENAI_API_KEY` as a server environment secret. The model can be changed with `OPENAI_MODEL`.

## Run the backend
Requires Node.js 20+:
```sh
cd server
OPENAI_API_KEY="server-secret" OPENAI_MODEL="gpt-5-mini" npm start
```
Deploy behind HTTPS and enter `https://your-host.example/chat` in the mod. Before public deployment, add authentication and rate limiting. Do not expose a development server publicly.

## Protocol
The server returns `REPLY|text` and one or more `OBJECT|id|x|y|scale|rotation` lines. The mod allows up to 350 objects and requires the player to press APPLY LAYOUT. This first prototype creates new layouts; it does not yet modify prior objects.

## Build
GitHub Actions builds Android arm64. A successful compile does not replace an in-game test on Geometry Dash 2.2091.
