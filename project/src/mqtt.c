#include "../include/mqtt.h"
#include <stdio.h>

static char topic[2][200] = {{0}};
static MQTTClient client;
//static int id =10000;
volatile static MQTTClient_deliveryToken deliveredtoken;

/* paho 回调前置声明：定义在文件后半部分，这里先声明 */
void delivered(void *context, MQTTClient_deliveryToken dt);
int  msgarrvd(void *context, char *topicName, int topicLen, MQTTClient_message *message);
void connlost(void *context, char *cause);

void pack_topic(char * dev_name, char * pro_id)
{
	sprintf(topic[0], "$sys/%s/%s/thing/property/post/reply", pro_id, dev_name);	//订阅
	sprintf(topic[1], "$sys/%s/%s/thing/property/post", pro_id, dev_name);			//发布
}

// 发送成功后callback
void delivered(void *context, MQTTClient_deliveryToken dt)
{
	printf("Message with token value %d delivery confirmed\n", dt);
	deliveredtoken = dt;
}
// 接收到消息的callback
int msgarrvd(void *context, char *topicName, int topicLen, MQTTClient_message *message)
{
	int i;
	char* payloadptr;

	printf("Message arrived\n");
	printf("     topic: %s\n", topicName);
	printf("   message: ");

	payloadptr = (char*)message->payload;
	for(i=0; i<message->payloadlen; i++)
	{
		putchar(*payloadptr++);
	}
	putchar('\n');
	MQTTClient_freeMessage(&message);
	MQTTClient_free(topicName);
	return 1;
}

int mqtt_init(void)
{
    int rc;

    pack_topic(DEV_NAME, PRODUCT_ID);

    rc = MQTTClient_create(&client, NEW_ADDRESS, CLIENTID,
                           MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (MQTTCLIENT_SUCCESS != rc)
    {
        printf("[mqtt] create failed: %d\n", rc);
        return -1;
    }

    {
        MQTTClient_connectOptions opt = MQTTClient_connectOptions_initializer;

        opt.keepAliveInterval = 20;
        opt.cleansession      = 1;
        opt.username          = PRODUCT_ID;
        opt.password          = PASSWD;

        MQTTClient_setCallbacks(client, NULL, connlost, msgarrvd, delivered);

        rc = MQTTClient_connect(client, &opt);
        if (MQTTCLIENT_SUCCESS != rc)
        {
            printf("[mqtt] connect failed: %d\n", rc);
            MQTTClient_destroy(&client);
            return -1;
        }
    }

    printf("[mqtt] connected: %s\n", NEW_ADDRESS);
    return 0;
}

int mqtt_is_connected(void)
{
    return (NULL != client) && MQTTClient_isConnected(client);
}

int mqtt_report(float pressure, float stroke, float area, float freq)
{
    static int msg_id = 10000;
    char payload[320];
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc;

    if (!mqtt_is_connected()) return -1;

    snprintf(payload, sizeof(payload),
        "{\"id\":\"%d\",\"version\":\"1.0\",\"params\":{"
        "\"pressure\":{\"value\":%.2f},"
        "\"stroke\":{\"value\":%.3f},"
        "\"area\":{\"value\":%.2f},"
        "\"freq\":{\"value\":%.1f}}}",
        msg_id++, pressure, stroke, area, freq);

    pubmsg.payload    = payload;
    pubmsg.payloadlen = (int)strlen(payload);
    pubmsg.qos        = 0;
    pubmsg.retained   = 0;

    rc = MQTTClient_publishMessage(client, topic[1], &pubmsg, &token);
    if (MQTTCLIENT_SUCCESS != rc)
    {
        printf("[mqtt] publish failed: %d\n", rc);
        return -1;
    }
    return 0;
}

void connlost(void *context, char *cause)
{
    printf("[mqtt] 掉线: %s\n", cause ? cause : "unknown");
}

void mqtt_deinit()
{
    MQTTClient_disconnect(client, 10000);
    MQTTClient_destroy(&client);
}

/*
int main(void)
{
	mqtt_init();
    while(1)
    {
        mqtt_send("id", 1);
        mqtt_send("temp", rand()%50*0.1);
        mqtt_send("hum", rand()%100*0.1);
 
        //mqtt_send("tmp", 20);
    }
    mqtt_deinit();
	return 0;
}
*/


