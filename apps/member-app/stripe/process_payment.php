<?php


$customerId = "cus_QgzSWsBNZEFsVB";
$secretKey = 'sk_test_REMOVED';
$amount = 1000; // Amount in cents, e.g., $10.00


$ch = curl_init();


// Set the URL and other options
curl_setopt($ch, CURLOPT_URL, "https://api.stripe.com/v1/charges");
curl_setopt($ch, CURLOPT_RETURNTRANSFER, true);
curl_setopt($ch, CURLOPT_USERPWD, $secretKey); // Replace with your actual secret key
curl_setopt($ch, CURLOPT_POST, true);
curl_setopt($ch, CURLOPT_POSTFIELDS, http_build_query([
    'amount' => 2000,
    'currency' => 'usd',
    'customer' => $customerId // Replace with the actual customer ID
]));

// Execute the request and fetch the response
$response = curl_exec($ch);

// Check for errors
if ($response === false) {
    $error = curl_error($ch);
    echo "cURL Error: $error";
} else {
    // Decode the JSON response
    $charge = json_decode($response, true);
    print_r($charge);

    // Print the charge details
    echo "Charge ID: " . $charge['id'] . "\n";
    echo "Amount: " . $charge['amount'] . "\n";
    echo "Currency: " . $charge['currency'] . "\n";
    echo "Customer: " . $charge['customer'] . "\n";
}

// Close the cURL session
curl_close($ch);

/*
(
    [id] => ch_3PpbVKI5NdLwf5Wm0XffYNVg
    [object] => charge
    [amount] => 2000
    [amount_captured] => 2000
    [amount_refunded] => 0
    [application] => 
    [application_fee] => 
    [application_fee_amount] => 
    [balance_transaction] => txn_3PpbVKI5NdLwf5Wm0oZDSZ86
    [billing_details] => Array
        (
            [address] => Array
                (
                    [city] => 
                    [country] => 
                    [line1] => 
                    [line2] => 
                    [postal_code] => 
                    [state] => 
                )

            [email] => 
            [name] => 
            [phone] => 
        )

    [calculated_statement_descriptor] => THHEK CLUB EASYCOM D&S
    [captured] => 1
    [created] => 1724096678
    [currency] => usd
    [customer] => cus_QgzSWsBNZEFsVB
    [description] => 
    [destination] => 
    [dispute] => 
    [disputed] => 
    [failure_balance_transaction] => 
    [failure_code] => 
    [failure_message] => 
    [fraud_details] => Array
        (
        )

    [invoice] => 
    [livemode] => 
    [metadata] => Array
        (
        )

    [on_behalf_of] => 
    [order] => 
    [outcome] => Array
        (
            [network_status] => approved_by_network
            [reason] => 
            [risk_level] => normal
            [risk_score] => 6
            [seller_message] => Payment complete.
            [type] => authorized
        )

    [paid] => 1
    [payment_intent] => 
    [payment_method] => card_1PpbTQI5NdLwf5WmhTmbvww8
    [payment_method_details] => Array
        (
            [card] => Array
                (
                    [amount_authorized] => 2000
                    [authorization_code] => 
                    [brand] => visa
                    [checks] => Array
                        (
                            [address_line1_check] => 
                            [address_postal_code_check] => 
                            [cvc_check] => 
                        )

                    [country] => US
                    [exp_month] => 8
                    [exp_year] => 2025
                    [extended_authorization] => Array
                        (
                            [status] => disabled
                        )

                    [fingerprint] => 0jlMayRjGq0CYYyI
                    [funding] => credit
                    [incremental_authorization] => Array
                        (
                            [status] => unavailable
                        )

                    [installments] => 
                    [last4] => 4242
                    [mandate] => 
                    [multicapture] => Array
                        (
                            [status] => unavailable
                        )

                    [network] => visa
                    [network_token] => Array
                        (
                            [used] => 
                        )

                    [overcapture] => Array
                        (
                            [maximum_amount_capturable] => 2000
                            [status] => unavailable
                        )

                    [three_d_secure] => 
                    [wallet] => 
                )

            [type] => card
        )

    [receipt_email] => 
    [receipt_number] => 
    [receipt_url] => https://pay.stripe.com/receipts/payment/CAcaFwoVYWNjdF8xUDNLWGpJNU5kTHdmNVdtKKfBjrYGMgb9rzmvMOo6LBbF7hpfCYVwRW6ZT8GFKyW9LHuCuFQ28eIML62QCVn4WqwacS-D8hyMXR-Y
    [refunded] => 
    [review] => 
    [shipping] => 
    [source] => Array
        (
            [id] => card_1PpbTQI5NdLwf5WmhTmbvww8
            [object] => card
            [address_city] => 
            [address_country] => 
            [address_line1] => 
            [address_line1_check] => 
            [address_line2] => 
            [address_state] => 
            [address_zip] => 
            [address_zip_check] => 
            [brand] => Visa
            [country] => US
            [customer] => cus_QgzSWsBNZEFsVB
            [cvc_check] => 
            [dynamic_last4] => 
            [exp_month] => 8
            [exp_year] => 2025
            [fingerprint] => 0jlMayRjGq0CYYyI
            [funding] => credit
            [last4] => 4242
            [metadata] => Array
                (
                )

            [name] => 
            [tokenization_method] => 
            [wallet] => 
        )

    [source_transfer] => 
    [statement_descriptor] => 
    [statement_descriptor_suffix] => 
    [status] => succeeded
    [transfer_data] => 
    [transfer_group] => 
)
Charge ID: ch_3PpbVKI5NdLwf5Wm0XffYNVg
Amount: 2000
Currency: usd
Customer: cus_QgzSWsBNZEFsVB
*/
