FROM gcc:latest

WORKDIR /app

COPY . .

RUN make clean && make && mkdir -p /app/data

ENV DB_PATH=/app/data/estoque.db

VOLUME ["/app/data"]

CMD ["./build/sceV3"]
