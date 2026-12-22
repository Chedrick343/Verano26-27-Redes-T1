FROM gcc:latest
WORKDIR /app
COPY app/. .
RUN gcc -o app app.c
ENV __FLUSH_LOG yes
CMD [ "./app" ]
