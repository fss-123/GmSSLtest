
default:	build

clean:
	rm -rf Makefile objs

.PHONY:	default clean

build:
	$(MAKE) -f objs/Makefile

install:
	$(MAKE) -f objs/Makefile install

modules:
	$(MAKE) -f objs/Makefile modules

upgrade:
	/root/gmssl-study/day5/nginx-gmssl/sbin/nginx -t

	kill -USR2 `cat /root/gmssl-study/day5/nginx-gmssl/logs/nginx.pid`
	sleep 1
	test -f /root/gmssl-study/day5/nginx-gmssl/logs/nginx.pid.oldbin

	kill -QUIT `cat /root/gmssl-study/day5/nginx-gmssl/logs/nginx.pid.oldbin`

.PHONY:	build install modules upgrade
