// check existing domain
function checkDomain() {
    var domain_value = $("#domain").val();
    $.ajax({
        url: "{{BASE_PATH}}ajax/checkDomain",
        dataType: 'json',
        data: {
            domain: domain_value
        },
        success: function (data) {
            if (data.duplicate) {
                alert(data.message);
                $("#domain").addClass("redlight");
                $("#create").removeClass("greenlight");
            } else {
                $("#domain").removeClass("redlight");
                $("#create").addClass("greenlight");
            }
            invalidDomain = data.duplicate;
            $("#create").prop("disabled", data.duplicate);
        }
    });
}
