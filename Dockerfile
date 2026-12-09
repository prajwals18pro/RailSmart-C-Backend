FROM gcc:bookworm

RUN apt-get update && apt-get install -y git ca-certificates && rm -rf /var/lib/apt/lists/*

WORKDIR /app

RUN git clone --depth 1 https://github.com/cesanta/mongoose.git /tmp/mongoose && cp /tmp/mongoose/mongoose.c /app/ && cp /tmp/mongoose/mongoose.h /app/ && rm -rf /tmp/mongoose

COPY main.c .

RUN gcc -D_DEFAULT_SOURCE -std=c11 -O2 -Wall -Wextra main.c mongoose.c -o railsmart -pthread

ENV PORT=8000

EXPOSE 8000

CMD ["./railsmart"]
