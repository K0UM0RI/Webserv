# Webserv

An event-driven **HTTP/1.1 server written from scratch in C++98** using Linux `epoll`, built as part of the 1337 (42 Network) curriculum.

## Overview

Webserv implements a non-blocking, single-threaded web server modeled after NGINX. It handles concurrent client connections, chunked transfer encoding, file uploads, virtual hosting, custom error pages, and asynchronous CGI execution—all multiplexed through a single `epoll` event loop with zero external libraries.

## Key Features

- **Non-blocking `epoll` Event Loop** — Multiplexes listening sockets, client connections, and CGI `stdin`/`stdout` pipes without blocking or multithreading.
- **HTTP/1.1 Protocol & State Machine** — Per-client state machine (`READING_HEADERS` → `READING_BODY` → `PROCESSING` → `CGI_WAIT` → `SENDING_RESPONSE` → `DONE`) with persistent connections (`Keep-Alive`).
- **Request Body Handling** — Supports both `Content-Length` and `Transfer-Encoding: chunked`, streaming large payloads to disk with per-server and per-route `max_body_size` enforcement.
- **HTTP Methods & Routing** — Supports `GET`, `POST`, and `DELETE`, longest-prefix location matching, HTTP redirections (`301`), static file serving, URI sanitization, and HTML `autoindex` directory listings.
- **File Uploads** — Configurable per-route `upload_enable` and `upload_store` handling.
- **Asynchronous CGI** — Executes Python, PHP, Shell, and other CGI scripts via non-blocking pipes integrated into `epoll`, complete with timeout monitoring and RFC-style CGI environment variables.
- **Cookies & Virtual Hosting** — Parses `Cookie` headers, emits `Set-Cookie` headers, and routes requests across virtual hosts via `server_name`.
- **NGINX-Style Configuration** — Custom parser supporting multiple `server` and `location` blocks, custom `error_page` mappings, and per-route overrides.

## Architecture

```text
Webserv/
├── main.cpp                  # Entry point & config loading
├── config/                   # Sample NGINX-style server configs (config.conf, galaxy.conf)
├── configParser/             # Lexer/parser for server & location blocks
├── run_server/               # Socket setup, epoll loop, client & CGI event dispatch
├── Client/                   # HTTP request parser, chunked decoder, routing, uploads & response builder
├── cgi/                      # Non-blocking CGI process spawning, pipe I/O & environment setup
├── helpers/                  # Filesystem and string utilities
├── includes/                 # Header files
└── www/                      # Static assets, custom error pages & CGI demo scripts
```

## Build & Run

### Requirements
- Linux (`epoll`)
- `c++` compiler supporting C++98 (`g++` or `clang++`)
- `make`

### Compile

```bash
make
```

### Run

```bash
# Run with default configuration (config/config.conf, listening on 0.0.0.0:8080)
./webserv

# Or specify a custom configuration file
./webserv config/galaxy.conf
```

Then visit `http://localhost:8080` or test endpoints with `curl`:

```bash
curl -i http://localhost:8080/
curl -i -X POST -F "file=@README.md" http://localhost:8080/upload
curl -i http://localhost:8080/cgi-bin/env_dump.py
```

### Cleanup

```bash
make clean   # Remove object files
make fclean  # Remove object files and webserv binary
make re      # Rebuild from scratch
```
