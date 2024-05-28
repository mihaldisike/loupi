<?php
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    $input = file_get_contents('php://input');
    $data = json_decode($input, true);

    if (isset($data['token'])) {
        $token = $data['token'];
        
        $key = "sk_test_REMOVED";

        //create the customer 

        $ch = curl_init();

        // Set the URL and other options
        curl_setopt($ch, CURLOPT_URL, "https://api.stripe.com/v1/customers");
        curl_setopt($ch, CURLOPT_RETURNTRANSFER, true);
        curl_setopt($ch, CURLOPT_USERPWD, $key);
        curl_setopt($ch, CURLOPT_POST, true);
        curl_setopt($ch, CURLOPT_POSTFIELDS, http_build_query([
            'source' => 'tok_visa'
        ]));
        
        // Execute the request and fetch the response
        $response = curl_exec($ch);
        
        // Check for errors
        if ($response === false) {
            $error = curl_error($ch);
            echo "cURL Error: $error";
        } else {
            // Decode the JSON response
            print_r($response);
            /*
            { "id": "cus_QBnD8ar6xGv25P", "object": "customer", "address": null, "balance": 0, "created": 1716901202, "currency": null, "default_source": "card_1PLPdGCBOjnomgV3mJkpTyCM", "delinquent": false, "description": null, "discount": null, "email": null, "invoice_prefix": "331477F2", "invoice_settings": { "custom_fields": null, "default_payment_method": null, "footer": null, "rendering_options": null }, "livemode": false, "metadata": {}, "name": null, "phone": null, "preferred_locales": [], "shipping": null, "tax_exempt": "none", "test_clock": null }
            Customer ID: cus_QBnD8ar6xGv25P
            */

            $customer = json_decode($response, true);
        
            // Print the customer ID
            echo "Customer ID: " . $customer['id'];
        }
        file_put_contents('customer.dat', $customer['id'] . PHP_EOL );

        curl_close($ch);
    } else {
        echo json_encode(['success' => false, 'error' => 'Token not provided']);
    }
} else {
    echo json_encode(['success' => false, 'error' => 'Invalid request method']);
}
?>
