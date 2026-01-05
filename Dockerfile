FROM mfisherman/onetbb
WORKDIR /app
COPY . .

RUN g++ -std=c++17 historiogram.cpp -o histogram -ltbb

CMD ["./histogram"]