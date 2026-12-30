#!/bin/sh

source /jffs/softcenter/scripts/base.sh

kill_all_process(){
	killall perpboot >/dev/null 2>&1
	killall tinylog >/dev/null 2>&1
	killall perpd >/dev/null 2>&1
}

case $ACTION in
start)
	kill_all_process >/dev/null 2>&1
	sleep 1
	perpboot -d
	;;
stop)
	kill_all_process >/dev/null 2>&1
	;;
*)
	kill_all_process >/dev/null 2>&1
	sleep 1
	perpboot -d
	;;
esac
