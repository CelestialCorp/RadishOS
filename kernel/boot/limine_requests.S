.section .limine_requests,"a",@progbits
.balign 8

.global limine_requests_start_marker
.type limine_requests_start_marker,@object
limine_requests_start_marker:
    .quad 0xf6b8f4b39de7d1ae
    .quad 0xfab91a6940fcb9cf
    .quad 0x785c6ed015d3e316
    .quad 0x181e920a7852b9d9

.global limine_base_revision
.type limine_base_revision,@object
limine_base_revision:
    .quad 0xf9562b2d5c95a6c8
    .quad 0x6a7b384944536bdc
    .quad 6
.size limine_base_revision, .-limine_base_revision

.global limine_requests_end_marker
.type limine_requests_end_marker,@object
limine_requests_end_marker:
    .quad 0xadc0e0531bb10d03
    .quad 0x9572709f31764c62

.section .note.GNU-stack,"",@progbits
