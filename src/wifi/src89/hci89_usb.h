/* ../src/hci_usb.h for the rtw89 driver: the same names, so that carlink.c fits both. */
#ifndef HCI89_USB_H
#define HCI89_USB_H
struct rtw89_dev; struct rtw89_driver_info;
struct rtw89_dev *hci_usb_open(const struct rtw89_driver_info *info);
void hci_usb_close(void);
int hci_usb_poll(struct rtw89_dev *d, unsigned timeout_ms);   /* packets handled, negative: USB error */
int hci_usb_room(void);
#endif
