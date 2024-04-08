<?php

if ($_SERVER['QUERY_STRING'] === '' || empty($_COOKIE['adminer_permanent'])) {
    $_POST['auth'] = [
        'driver'    => 'server',
        'server'    => '{{IP}}',
        'username'  => '{{{USERNARME}}}',
        'password'  => '{{{PASSWD}}}',
        'db'        => '{{{DB}}}',
        'permanent' => 1,
    ];
}

// include original Adminer or Adminer Editor
include "./adminer.php";
