FROM gcc:13
WORKDIR /app
COPY . .
RUN mkdir -p build data && gcc src/*.c lib/civetweb.c -Ilib -Isrc -DNO_SSL -o build/cub_ums -lpthread -ldl -lm
ENV PORT=10000
CMD ["./build/cub_ums"]