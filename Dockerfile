FROM gcc:latest
WORKDIR /app
COPY . .
RUN make clean && make

CMD ["./build/sceV3"]
