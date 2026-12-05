FROM gcc:13-bookworm

RUN apt-get update && apt-get install -y --no-install-recommends libssl-dev && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN set -eu; \
    if [ ! -d backend/include ]; then \
      mkdir -p backend/include backend/src; \
      for file in *.hpp; do \
        if [ -f "$file" ]; then mv "$file" backend/include/; fi; \
      done; \
      for file in *.cpp; do \
        if [ -f "$file" ]; then mv "$file" backend/src/; fi; \
      done; \
    fi; \
    if [ ! -d frontend/js ]; then \
      mkdir -p frontend/css frontend/js; \
      for file in api.js app.js charts.js dsaVisualizer.js visualShelf.js; do \
        if [ -f "$file" ]; then mv "$file" frontend/js/; fi; \
      done; \
      if [ -f index.html ]; then mv index.html frontend/; fi; \
      if [ -f styles.css ]; then mv styles.css frontend/css/styles.css; fi; \
    fi; \
    mkdir -p data; \
    for file in sample_books.db library_config.cfg; do \
      if [ -f "$file" ]; then mv "$file" data/; fi; \
    done

RUN make

EXPOSE 8080

CMD ["./library_server", "8080", "data", "frontend"]
