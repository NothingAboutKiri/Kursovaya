FROM ubuntu:24.04 AS build
RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ make cmake libssl-dev libboost-dev libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . /src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    && cmake --build build --parallel 2

FROM ubuntu:24.04 AS runtime
RUN apt-get update && apt-get install -y --no-install-recommends libssl3t64 libpqxx-7.8t64 \
    && rm -rf /var/lib/apt/lists/*
RUN useradd --no-create-home --uid 10001 app \
    && mkdir -p /data && chown app:app /data
COPY --from=build /src/build/board-web-vuln /usr/local/bin/board-web-vuln
COPY --from=build /src/build/coursework /usr/local/bin/coursework
COPY config/profanity.txt /usr/local/share/coursework/profanity.txt
COPY config/shop.tsv /usr/local/share/coursework/shop.tsv
COPY config/boards.tsv /usr/local/share/coursework/boards.tsv
COPY resources/shop /usr/local/share/coursework/shop
COPY database/queries /usr/local/share/coursework/queries
ENV MOD_WORDS_FILE=/usr/local/share/coursework/profanity.txt
ENV SHOP_CATALOG=/usr/local/share/coursework/shop.tsv
ENV SHOP_DIR=/usr/local/share/coursework/shop
ENV BOARDS_CATALOG=/usr/local/share/coursework/boards.tsv
ENV QUERY_DIR=/usr/local/share/coursework/queries
USER app
WORKDIR /data
EXPOSE 8080

ENTRYPOINT ["board-web-vuln"]
CMD ["--host", "0.0.0.0", "--port", "8080", "--profile", "vuln"]
