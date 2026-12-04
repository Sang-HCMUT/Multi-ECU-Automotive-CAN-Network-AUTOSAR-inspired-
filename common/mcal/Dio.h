#ifndef DIO_H
#define DIO_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    DIO_CH_BRAKE_BTN = 0
} Dio_ChannelType;

typedef enum {
    DIO_LOW = 0,
    DIO_HIGH = 1
} Dio_LevelType;

/**
 * @brief Read logic level of an abstract DIO channel.
 */
Dio_LevelType Dio_ReadChannel(Dio_ChannelType channel);

#endif /* DIO_H */
