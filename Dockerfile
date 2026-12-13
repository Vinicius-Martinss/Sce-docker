FROM gcc:latest

WORKDIR /app

COPY . .

RUN make clean && make \
    && mkdir -p /app/data /app/seed \
    && mv /app/src/estoque.db /app/seed/estoque.db \
    && sed -i 's/\r$//' /app/entrypoint.sh \
    && chmod +x /app/entrypoint.sh

ENV DB_PATH=/app/data/estoque.db

VOLUME ["/app/data"]

ENTRYPOINT ["/app/entrypoint.sh"]
CMD ["./build/sceV3"]
