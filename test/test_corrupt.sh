args="-c1 localhost"

sudo tc qdisc replace dev lo root netem corrupt 30%
ft_ping $args
echo "--- ft_ping exit: $?"
echo
sudo tc qdisc del dev lo root 2>/dev/null