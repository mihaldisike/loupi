<?php
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    $input = file_get_contents('php://input');
    $data = json_decode($input, true);

    if (isset($data['token'])) {
        $token = $data['token'];

        $secretKey = 'your-secret-key-here';
        $amount = 1000; // Amount in cents, e.g., $10.00

        $ch = curl_init();

        curl_setopt($ch, CURLOPT_URL, 'https://api.stripe.com/v1/charges');
        curl_setopt($ch, CURLOPT_RETURNTRANSFER, 1);
        curl_setopt($ch, CURLOPT_POST, 1);
        curl_setopt($ch, CURLOPT_POSTFIELDS, http_build_query([
            'amount' => $amount,
            'currency' => 'usd',
            'source' => $token,
            'description' => 'Test Charge'
        ]));
        curl_setopt($ch, CURLOPT_USERPWD, $secretKey . ':');

        $response = curl_exec($ch);

        if (curl_errno($ch)) {
            echo json_encode(['success' => false, 'error' => curl_error($ch)]);
        } else {
            $response_data = json_decode($response, true);
            if (isset($response_data['error'])) {
                echo json_encode(['success' => false, 'error' => $response_data['error']['message']]);
            } else {
                echo json_encode(['success' => true]);
            }
        }

        curl_close($ch);
    } else {
        echo json_encode(['success' => false, 'error' => 'Token not provided']);
    }
} else {
    echo json_encode(['success' => false, 'error' => 'Invalid request method']);
}
?>
