<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <title>ttheK Link Payment</title>
    <script src="https://js.stripe.com/v3/"></script>
    <style>
        .StripeElement {
            box-sizing: border-box;
            height: 40px;
            padding: 10px 12px;
            border: 1px solid transparent;
            border-radius: 4px;
            background-color: white;
            box-shadow: 0 1px 3px 0 #e6ebf1;
            -webkit-transition: box-shadow 150ms ease;
            transition: box-shadow 150ms ease;
        }

        .StripeElement--focus {
            box-shadow: 0 1px 3px 0 #cfd7df;
        }

        .StripeElement--invalid {
            border-color: #fa755a;
        }

        .StripeElement--webkit-autofill {
            background-color: #fefde5 !important;
        }
    </style>
</head>
<body>
    <h2>Pay with Stripe</h2>
    <form id="payment-form">
        <div id="card-element" class="StripeElement">
            <!-- A Stripe Element will be inserted here. -->
        </div>
        <button id="submit">Pay Now</button>
    </form>

    <script>
        var stripe = Stripe('pk_test_51MhABKCBOjnomgV3qP8KsCdrm5A71Pqed3zuZTQdx06mIQLhXAa95PNfAks7OrTn98lTRU4tqNZP6p0rZzokdJKn00hJRv10YZ');
        var elements = stripe.elements();
        var card = elements.create('card');
        card.mount('#card-element');

        var form = document.getElementById('payment-form');
        form.addEventListener('submit', function(event) {
            event.preventDefault();

            stripe.createToken(card).then(function(result) {
                if (result.error) {
                    // Inform the customer that there was an error.
                    console.log(result.error.message);
                } else {
                    // Send the token to your server.
                    fetch('http://127.0.0.1/stripe/save_user.php', {
                        method: 'POST',
                        headers: {
                            'Content-Type': 'application/json'
                        },
                        body: JSON.stringify({
                            token: result.token.id
                        })
                    }).then(response => {
                        return response.json();
                    }).then(data => {
                        if (data.success) {
                            alert('Payment successful!');
                        } else {
                            alert('Payment failed: ' + data.error);
                        }
                    }).catch(error => {
                        console.error('Error:', error);
                    });
                }
            });
        });
    </script>
</body>
</html>
