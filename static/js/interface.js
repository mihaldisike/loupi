// Floating button

$(function () {
    var flag = 0;
    $('.addstuff').on('click', function () {
        if (flag == 0)
        {
            $(this).siblings('.one').animate({
                /*top: '550px',*/
                left: '28%',
            }, 200);
            $(this).siblings('.two').delay(200).animate({
                /*top: '600px',*/
                left: '32%'
            }, 200);
            $(this).siblings('.three').delay(300).animate({
                /*top: '600px',*/
                left: '36%'
            }, 200);
            $('.one i,.two i, .three i').delay(500).fadeIn(200);
            flag = 1;
        } else {
            $('.one, .two, .three').animate({
                /*top: '8%',*/
                left: "-90"
            }, 200);
            $('.one i,.two i, .three i').delay(500).fadeOut(200);
            flag = 0;
        }
    });
});
// Designs

$(function () {
    $(".sidebar-link").click(function () {
        $(".sidebar-link").removeClass("is-active");
        $(this).addClass("is-active");
    });
});
window.onload = function () {
// Automatically activate icon colors based on page location
// Get the current URL
    var currentUrl = window.location.pathname;
// Get the menu container
    var menuContainer = document.querySelector('.side-wrapper');
    if (menuContainer !== null) {
        // Get all the menu items within the menu container
        var menuItems = menuContainer.querySelectorAll('.side-menu a');
        // Loop through the menu items
        for (var i = 0; i < menuItems.length; i++) {
            var menuItemUrl = menuItems[i].getAttribute('href');
            // Check if the URL matches the current URL
            if (currentUrl === menuItemUrl) {
                menuItems[i].classList.add('is-active');
            }
        }
    }
}


function errorHandler2(data) {
    if (data.error) {
        alert(data.message);
        $("#" + data.markRed).parent().children()[2].classList.add("redlight");
        $("#" + data.markRed).addClass("redlight");
        //$("#jointthek").prop("disabled", data.error);
        // $("#jointthek").removeClass("greenlight");
        //$("#jointthek").prop("disabled", true);
        return true;
    }
    return false;
}


function processResults(data, page) {
    if(errorHandler2(data)){
        return {results: []};
    }
    return {results: data.results, pagination: data.pagination};
}

function  errorHandler1(jqXHR, status, error) {
    if (status === "abort") {
        return {results: []};
    }
    console.log(error + ": " + jqXHR.responseText);
    //alert("Bingo");
    return {results: []}; // Return dataset to load after error
}
;
// Update the Diter app
function updateDiTeR() {
    $.ajax({
        type: 'POST',
        url: 'switch.php?f=updateDiTeR',
        contentType: false,
        processData: false,
        success: function () {
            // check domain inserted
            // Get the domain input value
            window.location.href = '/';
        }
    });
}
;
// Create New Container form submission
function createNewContainer() {
    var data = {
        script: document.getElementById("script").value,
        domain: document.getElementById("domain").value,
        language: document.getElementById("language").value
    };
    $.ajax({
        type: 'POST',
        url: '/containers/createFromJson',
        data: JSON.stringify(data),
        dataType: 'json',
        contentType: false,
        processData: false,
        success: function (data) {
            if (data.error) {
                errorHandler2(data);
            } else {
                // check domain inserted
                // Get the domain input value
                window.location.href = 'containers.php';
            }
        },
        error: errorHandler1
    });
}
;


function toggleContent(buttonNumber) {
    // Get all content divs
    var contentDivs = document.querySelectorAll('.hideseek');

    // Hide all content
    contentDivs.forEach(function (contentElement) {
        contentElement.style.display = 'none';
    });

    // Show the content related to the clicked button
    var clickedContent = document.getElementById(`b${buttonNumber}`);
    if (clickedContent) {
        clickedContent.style.display = 'block';
    }
}

function toggleBySelect(selectValue) {
    //show the whole div
    document.getElementById('secondPart').classList.remove('hidden');

    // Add Hideseek to other options
    var allContentDivs = document.querySelectorAll('.extraoption');
    allContentDivs.forEach(function (div) {
        div.classList.add('hideseek');
    });

    // Get the corresponding content div based on the selected value
    var contentDiv = document.getElementById(selectValue);

    // If contentDiv is not null, remove the hideseek class and add the extraoption class
    if (contentDiv) {
        contentDiv.classList.remove('hideseek');
        contentDiv.classList.add('extraoption');
    }
}

