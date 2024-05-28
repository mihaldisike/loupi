curl https://api.stripe.com/v1/payment_methods \
  -u sk_test_REMOVED: \
  -G \
  --data-urlencode "customer=cus_QBnD8ar6xGv25P" \
  --data-urlencode "type=card"

