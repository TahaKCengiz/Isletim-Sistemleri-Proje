all:
	gcc -Wall -Wextra -pthread src/main.c src/config.c src/buffer.c src/producer.c src/consumer.c src/monitor.c src/common/utils.c -o producer_consumer
