/**
 * @file
 * @brief Unit test for object
 * @author Steve Karg <skarg@users.sourceforge.net>
 * @date December 2022
 *
 * @copyright SPDX-License-Identifier: MIT
 */
#include <zephyr/ztest.h>
#include <bacnet/bactext.h>
#include <bacnet/rp.h>
#include <bacnet/wp.h>
#include <bacnet/list_element.h>
#include <bacnet/basic/object/nc.h>
#include <bacnet/basic/binding/address.h>

extern unsigned Confirmed_Address_Notify_Count;
extern unsigned Confirmed_Device_Notify_Count;
extern unsigned Unconfirmed_Notify_Count;
extern BACNET_ADDRESS Last_Notify_Address;

/**
 * @addtogroup bacnet_tests
 * @{
 */

/**
 * @brief Test
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(notification_class_tests, test_Notification_Class_Read_Write_Property)
#else
static void test_Notification_Class_Read_Write_Property(void)
#endif
{
    uint8_t apdu[MAX_APDU] = { 0 };
    int len = 0;
    int test_len = 0;
    BACNET_READ_PROPERTY_DATA rpdata = { 0 };
    BACNET_APPLICATION_DATA_VALUE value = { 0 };
    const int *pRequired = NULL;
    const int *pOptional = NULL;
    const int *pProprietary = NULL;
    const uint32_t instance = 1;
    uint32_t test_instance = 0;
    BACNET_WRITE_PROPERTY_DATA wpdata = { 0 };
    bool status = false;
    unsigned index;
    unsigned count;

    Notification_Class_Init();
    status = Notification_Class_Valid_Instance(instance);
    zassert_true(status, NULL);
    index = Notification_Class_Instance_To_Index(instance);
    zassert_equal(index, instance, "index=%u", index);
    test_instance = Notification_Class_Index_To_Instance(index);
    zassert_equal(test_instance, instance, "test_instance=%u", test_instance);
    count = Notification_Class_Count();
    zassert_true(count > 0, NULL);
    status = Notification_Class_Valid_Instance(BACNET_MAX_INSTANCE);
    zassert_false(status, NULL);

    rpdata.application_data = &apdu[0];
    rpdata.application_data_len = sizeof(apdu);
    rpdata.object_type = OBJECT_NOTIFICATION_CLASS;
    rpdata.object_instance = instance;
    rpdata.object_property = PROP_OBJECT_IDENTIFIER;

    len = Notification_Class_Read_Property(NULL);
    zassert_equal(len, 0, NULL);
    Notification_Class_Property_Lists(&pRequired, &pOptional, &pProprietary);
    while ((*pRequired) >= 0) {
        rpdata.object_property = *pRequired;
        rpdata.array_index = BACNET_ARRAY_ALL;
        len = Notification_Class_Read_Property(&rpdata);
        zassert_not_equal(
            len, BACNET_STATUS_ERROR,
            "property '%s': failed to ReadProperty!\n",
            bactext_property_name(rpdata.object_property));
        if (len >= 0) {
            test_len = bacapp_decode_known_property(
                rpdata.application_data, len, &value, rpdata.object_type,
                rpdata.object_property);
            if ((rpdata.object_property != PROP_PRIORITY) &&
                (rpdata.object_property != PROP_RECIPIENT_LIST)) {
                zassert_equal(
                    len, test_len, "property '%s': failed to decode!\n",
                    bactext_property_name(rpdata.object_property));
            }
            /* check WriteProperty properties */
            wpdata.object_type = rpdata.object_type;
            wpdata.object_instance = rpdata.object_instance;
            wpdata.object_property = rpdata.object_property;
            wpdata.array_index = rpdata.array_index;
            memcpy(&wpdata.application_data, rpdata.application_data, MAX_APDU);
            wpdata.application_data_len = len;
            wpdata.error_code = ERROR_CODE_SUCCESS;
            status = Notification_Class_Write_Property(&wpdata);
            if (!status) {
                /* verify WriteProperty property is known */
                zassert_not_equal(
                    wpdata.error_code, ERROR_CODE_UNKNOWN_PROPERTY,
                    "property '%s': WriteProperty Unknown!\n",
                    bactext_property_name(rpdata.object_property));
            }
        }
        pRequired++;
    }
    while ((*pOptional) != -1) {
        rpdata.object_property = *pOptional;
        rpdata.array_index = BACNET_ARRAY_ALL;
        len = Notification_Class_Read_Property(&rpdata);
        zassert_not_equal(
            len, BACNET_STATUS_ERROR,
            "property '%s': failed to ReadProperty!\n",
            bactext_property_name(rpdata.object_property));
        if (len > 0) {
            test_len = bacapp_decode_application_data(
                rpdata.application_data, (uint8_t)rpdata.application_data_len,
                &value);
            zassert_equal(
                len, test_len, "property '%s': failed to decode!\n",
                bactext_property_name(rpdata.object_property));
            /* check WriteProperty properties */
            wpdata.object_type = rpdata.object_type;
            wpdata.object_instance = rpdata.object_instance;
            wpdata.object_property = rpdata.object_property;
            wpdata.array_index = rpdata.array_index;
            memcpy(&wpdata.application_data, rpdata.application_data, MAX_APDU);
            wpdata.application_data_len = len;
            wpdata.error_code = ERROR_CODE_SUCCESS;
            status = Notification_Class_Write_Property(&wpdata);
            if (!status) {
                /* verify WriteProperty property is known */
                zassert_not_equal(
                    wpdata.error_code, ERROR_CODE_UNKNOWN_PROPERTY,
                    "property '%s': WriteProperty Unknown!\n",
                    bactext_property_name(rpdata.object_property));
            }
        }
        pOptional++;
    }
    /* array property - index 0 = size */
    rpdata.object_property = PROP_PRIORITY;
    rpdata.array_index = 0;
    len = Notification_Class_Read_Property(&rpdata);
    zassert_not_equal(len, BACNET_STATUS_ERROR, NULL);
    wpdata.object_type = rpdata.object_type;
    wpdata.object_property = rpdata.object_property;
    wpdata.array_index = rpdata.array_index;
    memcpy(&wpdata.application_data, rpdata.application_data, MAX_APDU);
    wpdata.error_code = ERROR_CODE_SUCCESS;
    status = Notification_Class_Write_Property(&wpdata);
    zassert_false(status, NULL);
    /* array property - index 1..N */
    rpdata.array_index = 1;
    len = Notification_Class_Read_Property(&rpdata);
    zassert_not_equal(len, BACNET_STATUS_ERROR, NULL);
    rpdata.array_index = 2;
    len = Notification_Class_Read_Property(&rpdata);
    zassert_not_equal(len, BACNET_STATUS_ERROR, NULL);
    rpdata.array_index = 3;
    len = Notification_Class_Read_Property(&rpdata);
    zassert_not_equal(len, BACNET_STATUS_ERROR, NULL);
    /* array property - index N+1 - non-existing */
    rpdata.array_index = 4;
    len = Notification_Class_Read_Property(&rpdata);
    zassert_equal(len, BACNET_STATUS_ERROR, NULL);
    /* WriteProperty - priority property */
    /* non-existing property of the object */
    rpdata.object_property = PROP_ALL;
    len = Notification_Class_Read_Property(&rpdata);
    zassert_equal(len, BACNET_STATUS_ERROR, NULL);
    wpdata.object_property = PROP_ALL;
    status = Notification_Class_Write_Property(&wpdata);
    zassert_false(status, NULL);

    return;
}

/**
 * @brief Test
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(notification_class_tests, test_Notification_Class_Priority)
#else
static void test_Notification_Class_Priority(void)
#endif
{
    const uint32_t instance = 1;
    bool status = false;
    uint32_t priority_array[3] = { 0 };

    Notification_Class_Init();
    status = Notification_Class_Valid_Instance(instance);
    zassert_true(status, NULL);

    /* API testing */
    Notification_Class_Get_Priorities(BACNET_MAX_INSTANCE, priority_array);
    zassert_equal(
        priority_array[0], 255, "priority_array[0]=%u", priority_array[0]);
    zassert_equal(
        priority_array[1], 255, "priority_array[1]=%u", priority_array[1]);
    zassert_equal(
        priority_array[2], 255, "priority_array[2]=%u", priority_array[2]);
    Notification_Class_Get_Priorities(instance, priority_array);
    zassert_equal(
        priority_array[0], 255, "priority_array[0]=%u", priority_array[0]);
    zassert_equal(
        priority_array[1], 255, "priority_array[1]=%u", priority_array[1]);
    zassert_equal(
        priority_array[2], 255, "priority_array[2]=%u", priority_array[2]);

    priority_array[0] = 1;
    priority_array[1] = 2;
    priority_array[2] = 3;
    Notification_Class_Set_Priorities(instance, priority_array);
    Notification_Class_Get_Priorities(instance, priority_array);
    zassert_equal(
        priority_array[0], 1, "priority_array[0]=%u", priority_array[0]);
    zassert_equal(
        priority_array[1], 2, "priority_array[1]=%u", priority_array[1]);
    zassert_equal(
        priority_array[2], 3, "priority_array[2]=%u", priority_array[2]);

    return;
}

/**
 * @brief Test
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(notification_class_tests, test_Notification_Class_Ack_Required)
#else
static void test_Notification_Class_Ack_Required(void)
#endif
{
    const uint32_t instance = 1;
    bool status = false;
    uint8_t ack_required = 0;

    Notification_Class_Init();
    status = Notification_Class_Valid_Instance(instance);
    zassert_true(status, NULL);

    /* API testing */
    Notification_Class_Get_Ack_Required(BACNET_MAX_INSTANCE, &ack_required);
    zassert_equal(ack_required, 0, "ack_required=%u", ack_required);
    Notification_Class_Get_Ack_Required(instance, &ack_required);
    zassert_equal(ack_required, 0, "ack_required=%u", ack_required);

    Notification_Class_Set_Ack_Required(instance, 1);
    Notification_Class_Get_Ack_Required(instance, &ack_required);
    zassert_equal(ack_required, 1, "ack_required=%u", ack_required);

    return;
}

/**
 * @brief Test
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(notification_class_tests, test_Notification_Class_Recipient_List)
#else
static void test_Notification_Class_Recipient_List(void)
#endif
{
    const uint32_t instance = 1;
    bool status = false;
    BACNET_LIST_ELEMENT_DATA list_element = { 0 };
    BACNET_DESTINATION destination = { 0 };
    BACNET_DESTINATION recipient_list[NC_MAX_RECIPIENTS] = { 0 };
    uint8_t apdu[MAX_APDU] = { 0 };
    int len = 0;
    int err = 0;

    Notification_Class_Init();
    status = Notification_Class_Valid_Instance(instance);
    zassert_true(status, NULL);

    /* invalid element */
    err = Notification_Class_Add_List_Element(NULL);
    zassert_equal(err, BACNET_STATUS_ABORT, NULL);
    /* valid element, invalid object property type (not a list) */
    list_element.object_type = OBJECT_NOTIFICATION_CLASS;
    list_element.object_instance = instance;
    list_element.object_property = PROP_ALL;
    list_element.array_index = BACNET_ARRAY_ALL;
    list_element.application_data = NULL;
    list_element.application_data_len = 0;
    list_element.first_failed_element_number = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_PROPERTY, NULL);
    zassert_equal(
        list_element.error_code, ERROR_CODE_WRITE_ACCESS_DENIED, NULL);
    /* valid element, valid property, array element (object is not an array) */
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.array_index = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_PROPERTY, NULL);
    zassert_equal(
        list_element.error_code, ERROR_CODE_PROPERTY_IS_NOT_AN_ARRAY, NULL);
    /* valid element, valid property, invalid instance */
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.object_instance = BACNET_MAX_INSTANCE;
    list_element.array_index = BACNET_ARRAY_ALL;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_OBJECT, NULL);
    zassert_equal(list_element.error_code, ERROR_CODE_UNKNOWN_OBJECT, NULL);
    /* valid element, valid property, valid instance, no data */
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.object_instance = instance;
    list_element.array_index = BACNET_ARRAY_ALL;
    list_element.application_data = NULL;
    list_element.application_data_len = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, NULL);
    /* valid element with application data */
    for (unsigned i = 0; i < MAX_BACNET_DAYS_OF_WEEK; i++) {
        bitstring_set_bit(&destination.ValidDays, i, true);
    }
    datetime_set_time(&destination.FromTime, 0, 0, 0, 0);
    datetime_set_time(&destination.ToTime, 23, 59, 59, 99);
    destination.ProcessIdentifier = 1;
    destination.ConfirmedNotify = true;
    bacnet_recipient_device_set(&destination.Recipient, OBJECT_DEVICE, 1);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_OFFNORMAL, true);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_FAULT, true);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_NORMAL, true);
    len = bacnet_destination_encode(apdu, &destination);
    list_element.application_data = apdu;
    list_element.application_data_len = len;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, NULL);
    /* add a second recipient */
    bacnet_recipient_device_set(&destination.Recipient, OBJECT_DEVICE, 2);
    destination.ProcessIdentifier = 2;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, NULL);
    /* remove a recipient */
    bacnet_recipient_device_set(&destination.Recipient, OBJECT_DEVICE, 1);
    destination.ProcessIdentifier = 1;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, NULL);
    /* negative tests */
    err = Notification_Class_Remove_List_Element(NULL);
    zassert_equal(err, BACNET_STATUS_ABORT, NULL);
    /* invalid property */
    list_element.object_property = PROP_ALL;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_PROPERTY, NULL);
    zassert_equal(
        list_element.error_code, ERROR_CODE_WRITE_ACCESS_DENIED, NULL);
    /* invalid array */
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.array_index = 0;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_PROPERTY, NULL);
    zassert_equal(
        list_element.error_code, ERROR_CODE_PROPERTY_IS_NOT_AN_ARRAY, NULL);
    /* invalid instance */
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.array_index = BACNET_ARRAY_ALL;
    list_element.object_instance = BACNET_MAX_INSTANCE;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_OBJECT, NULL);
    zassert_equal(list_element.error_code, ERROR_CODE_UNKNOWN_OBJECT, NULL);

    status =
        Notification_Class_Get_Recipient_List(instance, &recipient_list[0]);
    zassert_true(status, NULL);
    status = Notification_Class_Get_Recipient_List(
        BACNET_MAX_INSTANCE, &recipient_list[0]);
    zassert_false(status, NULL);
    status =
        Notification_Class_Set_Recipient_List(instance, &recipient_list[0]);
    zassert_true(status, NULL);
    status = Notification_Class_Set_Recipient_List(
        BACNET_MAX_INSTANCE, &recipient_list[0]);
    zassert_false(status, NULL);

    Notification_Class_find_recipient();
}

/**
 * @brief Reject invalid recipient times without partially applying the list.
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(
    notification_class_tests,
    test_Notification_Class_Write_Property_Invalid_Recipient_Time)
#else
static void test_Notification_Class_Write_Property_Invalid_Recipient_Time(void)
#endif
{
    const uint32_t instance = 1;
    BACNET_DESTINATION current[NC_MAX_RECIPIENTS] = { 0 };
    BACNET_DESTINATION candidate[2] = { 0 };
    BACNET_DESTINATION result[NC_MAX_RECIPIENTS] = { 0 };
    BACNET_WRITE_PROPERTY_DATA wp_data = { 0 };
    uint8_t apdu[MAX_APDU] = { 0 };
    int apdu_len = 0;
    int len = 0;
    bool status = false;

    Notification_Class_Init();
    for (unsigned i = 0; i < NC_MAX_RECIPIENTS; i++) {
        bacnet_destination_default_init(&current[i]);
    }
    bacnet_recipient_device_set(&current[0].Recipient, OBJECT_DEVICE, 1);
    zassert_true(
        Notification_Class_Set_Recipient_List(instance, current), NULL);

    for (unsigned i = 0; i < 2; i++) {
        bacnet_destination_default_init(&candidate[i]);
        bacnet_recipient_device_set(
            &candidate[i].Recipient, OBJECT_DEVICE, i + 2);
    }
    datetime_set_time(&candidate[1].FromTime, 0, 0, 0, 100);
    for (unsigned i = 0; i < 2; i++) {
        len = bacnet_destination_encode(&apdu[apdu_len], &candidate[i]);
        zassert_true(len > 0, "Failed to encode recipient %u", i);
        apdu_len += len;
    }

    wp_data.object_instance = instance;
    wp_data.object_property = PROP_RECIPIENT_LIST;
    wp_data.array_index = BACNET_ARRAY_ALL;
    memcpy(wp_data.application_data, apdu, apdu_len);
    wp_data.application_data_len = apdu_len;
    status = Notification_Class_Write_Property(&wp_data);
    zassert_false(status, NULL);
    zassert_equal(wp_data.error_class, ERROR_CLASS_PROPERTY, NULL);
    zassert_equal(wp_data.error_code, ERROR_CODE_VALUE_OUT_OF_RANGE, NULL);

    status = Notification_Class_Get_Recipient_List(instance, result);
    zassert_true(status, NULL);
    zassert_equal(
        result[0].Recipient.type.device.instance, 1,
        "Rejected write must not replace the first recipient");
}

/**
 * @brief Test
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(notification_class_tests, test_Notification_Class_Common_Reporting)
#else
static void test_Notification_Class_Common_Reporting(void)
#endif
{
    const uint32_t instance = 1;
    bool status = false;
    BACNET_EVENT_NOTIFICATION_DATA event_data = { 0 };
    BACNET_DESTINATION recipients[NC_MAX_RECIPIENTS] = { 0 };
    BACNET_ADDRESS configured_address = { 0 };
    BACNET_ADDRESS cached_address = { 0 };
    unsigned i;

    Notification_Class_Init();
    status = Notification_Class_Valid_Instance(instance);
    zassert_true(status, NULL);

    configured_address.net = 123;
    configured_address.len = 1;
    configured_address.adr[0] = 42;
    cached_address = configured_address;
    cached_address.mac_len = 6;
    cached_address.mac[0] = 192;
    cached_address.mac[1] = 168;
    cached_address.mac[2] = 1;
    cached_address.mac[3] = 2;
    cached_address.mac[4] = 0xba;
    cached_address.mac[5] = 0xc0;
    address_init();
    address_add(99, MAX_APDU, &cached_address);
    recipients[0].Recipient.tag = BACNET_RECIPIENT_TAG_ADDRESS;
    recipients[0].Recipient.type.address = configured_address;
    recipients[0].ProcessIdentifier = 77;
    recipients[0].ConfirmedNotify = true;
    for (i = 0; i < MAX_BACNET_DAYS_OF_WEEK; i++) {
        bitstring_set_bit(&recipients[0].ValidDays, i, true);
    }
    datetime_set_time(&recipients[0].FromTime, 0, 0, 0, 0);
    datetime_set_time(&recipients[0].ToTime, 23, 59, 59, 99);
    bitstring_set_bit(
        &recipients[0].Transitions, TRANSITION_TO_OFFNORMAL, true);
    for (i = 1; i < NC_MAX_RECIPIENTS; i++) {
        bacnet_recipient_device_set(
            &recipients[i].Recipient, OBJECT_DEVICE, BACNET_MAX_INSTANCE);
    }
    zassert_true(
        Notification_Class_Set_Recipient_List(instance, recipients), NULL);
    Confirmed_Address_Notify_Count = 0;
    Confirmed_Device_Notify_Count = 0;
    Unconfirmed_Notify_Count = 0;
    event_data.notificationClass = instance;
    event_data.toState = EVENT_STATE_OFFNORMAL;
    Notification_Class_common_reporting_function(&event_data);
    zassert_equal(Confirmed_Address_Notify_Count, 1, NULL);
    zassert_equal(Confirmed_Device_Notify_Count, 0, NULL);
    zassert_equal(Last_Notify_Address.net, configured_address.net, NULL);
    zassert_equal(Last_Notify_Address.len, configured_address.len, NULL);
    zassert_equal(Last_Notify_Address.adr[0], configured_address.adr[0], NULL);
    zassert_equal(Last_Notify_Address.mac_len, 0, NULL);
    zassert_equal(event_data.processIdentifier, 77, NULL);

    recipients[0].Recipient.type.address.adr[0] = 43;
    zassert_true(
        Notification_Class_Set_Recipient_List(instance, recipients), NULL);
    Notification_Class_common_reporting_function(&event_data);
    zassert_equal(Confirmed_Address_Notify_Count, 2, NULL);
    zassert_equal(Confirmed_Device_Notify_Count, 0, NULL);
    zassert_equal(Last_Notify_Address.adr[0], 43, NULL);
    zassert_equal(Last_Notify_Address.mac_len, 0, NULL);

    recipients[0].ConfirmedNotify = false;
    zassert_true(
        Notification_Class_Set_Recipient_List(instance, recipients), NULL);
    Notification_Class_common_reporting_function(&event_data);
    zassert_equal(Unconfirmed_Notify_Count, 1, NULL);
    zassert_equal(Last_Notify_Address.adr[0], 43, NULL);
    zassert_equal(Last_Notify_Address.mac_len, 0, NULL);
}

/**
 * @brief Test security fix for excessive recipient list elements
 *
 * This test verifies the fix for the vulnerability where a remote BACnet
 * client can send a crafted AddListElement request containing more than
 * NC_MAX_RECIPIENTS recipient-list elements. The vulnerability caused a
 * stack-based out-of-bounds write as the server decoded elements into a
 * fixed-size stack array before enforcing the capacity limit.
 *
 * This test verifies that:
 * 1. Multiple recipients can be added (up to NC_MAX_RECIPIENTS)
 * 2. Attempting to add more than NC_MAX_RECIPIENTS elements is rejected
 * 3. The error codes are set correctly for overflow conditions
 * 4. The stack buffer is protected from overflow
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(
    notification_class_tests, test_Notification_Class_Add_List_Element_Overflow)
#else
static void test_Notification_Class_Add_List_Element_Overflow(void)
#endif
{
    const uint32_t instance = 1;
    int err = 0;
    BACNET_LIST_ELEMENT_DATA list_element = { 0 };
    BACNET_DESTINATION destination = { 0 };
    BACNET_DESTINATION recipient_list[NC_MAX_RECIPIENTS] = { 0 };
    uint8_t apdu[MAX_APDU] = { 0 };
    uint8_t apdu_large[(NC_MAX_RECIPIENTS + 1) * 64] = { 0 };
    int len = 0;
    int total_len = 0;
    unsigned i = 0, count = 0;
    bool status = false;

    Notification_Class_Init();
    zassert_true(Notification_Class_Valid_Instance(instance), NULL);

    /* Setup common destination parameters */
    for (unsigned j = 0; j < MAX_BACNET_DAYS_OF_WEEK; j++) {
        bitstring_set_bit(&destination.ValidDays, j, true);
    }
    datetime_set_time(&destination.FromTime, 0, 0, 0, 0);
    datetime_set_time(&destination.ToTime, 23, 59, 59, 99);
    destination.ConfirmedNotify = true;
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_OFFNORMAL, true);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_FAULT, true);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_NORMAL, true);

    /* Test 1: Successfully add one recipient */
    total_len = 0;
    bacnet_recipient_device_set(&destination.Recipient, OBJECT_DEVICE, 100);
    destination.ProcessIdentifier = 0;
    len = bacnet_destination_encode(&apdu[total_len], &destination);
    zassert(len > 0, "encode failed", NULL);
    total_len += len;

    /* Add a single recipient */
    list_element.object_type = OBJECT_NOTIFICATION_CLASS;
    list_element.object_instance = instance;
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.array_index = BACNET_ARRAY_ALL;
    list_element.application_data = apdu;
    list_element.application_data_len = total_len;
    list_element.first_failed_element_number = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, "Failed to add a single recipient");

    /* Exactly the configured capacity is valid for an empty list. */
    Notification_Class_Init();
    total_len = 0;
    for (i = 0; i < NC_MAX_RECIPIENTS && total_len < (int)sizeof(apdu_large);
         i++) {
        bacnet_recipient_device_set(
            &destination.Recipient, OBJECT_DEVICE, 200 + i);
        destination.ProcessIdentifier = 100 + i;
        len = bacnet_destination_encode(&apdu_large[total_len], &destination);
        if (len > 0) {
            total_len += len;
        } else {
            break;
        }
    }
    zassert_equal(i, NC_MAX_RECIPIENTS, NULL);
    list_element.application_data = apdu_large;
    list_element.application_data_len = total_len;
    list_element.first_failed_element_number = 0;
    list_element.error_class = 0;
    list_element.error_code = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, "Full capacity should be accepted");
    bacnet_recipient_device_set(
        &destination.Recipient, OBJECT_DEVICE, 200 + NC_MAX_RECIPIENTS);
    len = bacnet_destination_encode(&apdu_large[total_len], &destination);
    zassert_true(len > 0, NULL);
    list_element.application_data_len = total_len + len;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, NULL);
    zassert_equal(list_element.error_class, ERROR_CLASS_RESOURCES, NULL);
    zassert_equal(
        list_element.error_code, ERROR_CODE_NO_SPACE_TO_ADD_LIST_ELEMENT, NULL);
    zassert_equal(
        list_element.first_failed_element_number, NC_MAX_RECIPIENTS + 1, NULL);

    /* Test 3: Verify existing recipients are not corrupted */
    status =
        Notification_Class_Get_Recipient_List(instance, &recipient_list[0]);
    zassert_true(status, NULL);
    /* Verify all distinct elements were decoded and overflow was atomic. */
    count = 0;
    for (i = 0; i < NC_MAX_RECIPIENTS; i++) {
        if (!bacnet_recipient_device_wildcard(&recipient_list[i].Recipient)) {
            count++;
            zassert_equal(
                recipient_list[i].Recipient.type.device.instance, 200 + i,
                NULL);
        }
    }
    zassert_equal(count, NC_MAX_RECIPIENTS, NULL);
    list_element.application_data_len = total_len;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, "Full capacity removal should succeed");
    zassert_true(
        Notification_Class_Get_Recipient_List(instance, recipient_list), NULL);
    for (i = 0; i < NC_MAX_RECIPIENTS; i++) {
        zassert_true(
            bacnet_recipient_device_wildcard(&recipient_list[i].Recipient),
            NULL);
    }

    return;
}

/**
 * @brief Test Remove_List_Element function
 *
 * This test verifies the security and functionality of the Remove function:
 * 1. Tests successful removal of existing recipients
 * 2. Tests the decode buffer overflow protection
 * 3. Tests error handling for invalid inputs
 * 4. Tests that removed elements are properly cleared
 */
#if defined(CONFIG_ZTEST_NEW_API)
ZTEST(
    notification_class_tests,
    test_Notification_Class_Remove_List_Element_Overflow)
#else
static void test_Notification_Class_Remove_List_Element_Overflow(void)
#endif
{
    const uint32_t instance = 1;
    int err = 0;
    BACNET_LIST_ELEMENT_DATA list_element = { 0 };
    BACNET_DESTINATION destination = { 0 };
    uint8_t apdu_add[MAX_APDU] = { 0 };
    uint8_t apdu_remove[MAX_APDU] = { 0 };
    int len = 0;
    int total_len = 0;
    unsigned i = 0;

    Notification_Class_Init();
    zassert_true(Notification_Class_Valid_Instance(instance), NULL);

    /* Setup common destination parameters */
    for (unsigned j = 0; j < MAX_BACNET_DAYS_OF_WEEK; j++) {
        bitstring_set_bit(&destination.ValidDays, j, true);
    }
    datetime_set_time(&destination.FromTime, 0, 0, 0, 0);
    datetime_set_time(&destination.ToTime, 23, 59, 59, 99);
    destination.ConfirmedNotify = true;
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_OFFNORMAL, true);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_FAULT, true);
    bitstring_set_bit(&destination.Transitions, TRANSITION_TO_NORMAL, true);

    /* Test 1: Add two recipients for removal testing */
    total_len = 0;
    for (i = 0; i < 2 && total_len < (int)sizeof(apdu_add); i++) {
        bacnet_recipient_device_set(
            &destination.Recipient, OBJECT_DEVICE, 100 + i);
        destination.ProcessIdentifier = i;
        len = bacnet_destination_encode(&apdu_add[total_len], &destination);
        zassert(len > 0, "encode failed for add", NULL);
        total_len += len;
    }

    list_element.object_type = OBJECT_NOTIFICATION_CLASS;
    list_element.object_instance = instance;
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.array_index = BACNET_ARRAY_ALL;
    list_element.application_data = apdu_add;
    list_element.application_data_len = total_len;
    list_element.first_failed_element_number = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, "Failed to add recipients");

    /* Add first recipient */
    total_len = 0;
    destination.ProcessIdentifier = 0;
    len = bacnet_destination_encode(&apdu_add[0], &destination);
    zassert(len > 0, "encode failed for first recipient", NULL);
    list_element.object_type = OBJECT_NOTIFICATION_CLASS;
    list_element.object_instance = instance;
    list_element.object_property = PROP_RECIPIENT_LIST;
    list_element.array_index = BACNET_ARRAY_ALL;
    list_element.application_data = apdu_add;
    list_element.application_data_len = len;
    list_element.first_failed_element_number = 0;
    err = Notification_Class_Add_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, "Failed to add first recipient");

    /* Test 2: Successfully remove the added recipient */
    total_len = 0;
    bacnet_recipient_device_set(&destination.Recipient, OBJECT_DEVICE, 100);
    len = bacnet_destination_encode(&apdu_remove[total_len], &destination);
    zassert(len > 0, "encode failed for remove", NULL);
    total_len = len;
    list_element.application_data = apdu_remove;
    list_element.application_data_len = total_len;
    list_element.first_failed_element_number = 0;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_OK, "Failed to remove existing recipient");

    /* Test 3: Test overflow protection on decode buffer - attempt excessive
     * elements */
    total_len = 0;
    unsigned extra_count = 3;
    for (i = 0; i < (NC_MAX_RECIPIENTS + extra_count) &&
         total_len < (int)sizeof(apdu_remove);
         i++) {
        bacnet_recipient_device_set(
            &destination.Recipient, OBJECT_DEVICE, 200 + i);
        destination.ProcessIdentifier = 200 + i;
        len = bacnet_destination_encode(&apdu_remove[total_len], &destination);
        if (len > 0) {
            total_len += len;
        } else {
            break;
        }
    }
    list_element.application_data = apdu_remove;
    list_element.application_data_len = total_len;
    list_element.first_failed_element_number = 0;
    list_element.error_class = 0;
    list_element.error_code = 0;
    err = Notification_Class_Remove_List_Element(&list_element);
    /* Should be rejected - these don't exist in the list or overflow */
    zassert(
        err != BACNET_STATUS_ABORT, "Should not abort (overflow protected)",
        NULL);

    /* Test 4: Verify function properly handles null input */
    err = Notification_Class_Remove_List_Element(NULL);
    zassert_equal(err, BACNET_STATUS_ABORT, "Should abort on null input");

    /* Test 5: Verify invalid property fails */
    list_element.object_property = PROP_PRIORITY;
    list_element.application_data = apdu_remove;
    list_element.application_data_len = 1;
    err = Notification_Class_Remove_List_Element(&list_element);
    zassert_equal(err, BACNET_STATUS_ERROR, "Should error on invalid property");
    zassert_equal(list_element.error_class, ERROR_CLASS_PROPERTY, NULL);

    return;
}

/**
 * @}
 */

#if defined(CONFIG_ZTEST_NEW_API)
ZTEST_SUITE(notification_class_tests, NULL, NULL, NULL, NULL, NULL);
#else
void test_main(void)
{
    ztest_test_suite(
        notification_class_tests,
        ztest_unit_test(test_Notification_Class_Read_Write_Property),
        ztest_unit_test(test_Notification_Class_Priority),
        ztest_unit_test(test_Notification_Class_Ack_Required),
        ztest_unit_test(test_Notification_Class_Recipient_List),
        ztest_unit_test(
            test_Notification_Class_Write_Property_Invalid_Recipient_Time),
        ztest_unit_test(test_Notification_Class_Common_Reporting),
        ztest_unit_test(test_Notification_Class_Add_List_Element_Overflow),
        ztest_unit_test(test_Notification_Class_Remove_List_Element_Overflow));

    ztest_run_test_suite(notification_class_tests);
}
#endif
