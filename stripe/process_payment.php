<?php


$customerId = trim(file_get_contents("customer.dat"));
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