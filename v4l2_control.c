#include"header.h"

struct variable 
{
    int      control_index;
    uint32_t selected_category;
    uint32_t selected_control;

}variables;

int v4l2_class_fetch()
{
    int choice;
    int ch;
    struct v4l2_query_ext_ctrl getcontrol;

    variables.control_index = 0;

    memset(&getcontrol, 0, sizeof(getcontrol));
    getcontrol.id = V4L2_CTRL_FLAG_NEXT_CTRL;

    while (ioctl(fd, VIDIOC_QUERY_EXT_CTRL, &getcontrol) == 0)
    {
        if (getcontrol.type == V4L2_CTRL_TYPE_CTRL_CLASS)
        {
            printf("%d. %s\n",++variables.control_index, getcontrol.name);
        }
        getcontrol.id |= V4L2_CTRL_FLAG_NEXT_CTRL;
    }

    if (variables.control_index == 0)
    {
        printf("No control categories available.\n");
        return FAILURE;
    }

    printf("%d. Back\n", variables.control_index + 1);
    printf("Enter your choice: ");

    if (scanf("%d", &choice) != 1)
    {
        printf("Invalid input\n");
        while ((ch = getchar()) != '\n' && ch != EOF);
        return FAILURE;
    }

    if (choice == variables.control_index + 1)
        return BACK;

    if (choice < 1 || choice > variables.control_index)
    {
        printf("invalid choice.\n");
        return FAILURE;
    }
    variables.control_index = 0;

    memset(&getcontrol, 0, sizeof(getcontrol));
    getcontrol.id = V4L2_CTRL_FLAG_NEXT_CTRL;

    while (ioctl(fd, VIDIOC_QUERY_EXT_CTRL, &getcontrol) == 0)
    {
        if (getcontrol.type == V4L2_CTRL_TYPE_CTRL_CLASS)
        {
            variables.control_index++;

            if (variables.control_index == choice)
            {
                variables.selected_category = V4L2_CTRL_ID2CLASS(getcontrol.id);
                break;
            }
        }

        getcontrol.id |= V4L2_CTRL_FLAG_NEXT_CTRL;
    }
    return SUCCESS;
}

void v4l2_integer_display(struct v4l2_query_ext_ctrl *control)
{
    struct v4l2_control current = {0};
    current.id = control->id;
     printf("Min=%lld Max=%lld Step=%llu Default=%lld ",(long long)control->minimum,(long long)control->maximum,(unsigned long long)control->step,
            (long long)control->default_value);
    if (ioctl(fd, VIDIOC_G_CTRL, &current) == 0)
    {
        printf("Current=%d\n", current.value);
    }
    else
    {
        printf("Current=N/A\n");
    }

}

void v4l2_boolean_display(struct v4l2_query_ext_ctrl *control)
{
    struct v4l2_control current = {0};
    current.id = control->id;

    printf("Options=0:Disabled, 1:Enabled Default=%s ",control->default_value ? "Enabled" : "Disabled");

    if (ioctl(fd, VIDIOC_G_CTRL, &current) == 0)
    {
        printf("Current=%s\n", current.value ? "Enabled" : "Disabled");
    }
    else
    {
        printf("Current=N/A\n");
    }
}

void v4l2_menu_display(struct v4l2_query_ext_ctrl *control)
{
    struct v4l2_querymenu querymenu = {0};
    struct v4l2_control current = {0};

    for (int i = control->minimum; i <= control->maximum; i++)
    {
        memset(&querymenu, 0, sizeof(querymenu));
        querymenu.id = control->id;
        querymenu.index = i;

        if (ioctl(fd, VIDIOC_QUERYMENU, &querymenu) == 0)
        {
            if (control->type == V4L2_CTRL_TYPE_MENU)
            {
                printf("%d:%s, ", i, querymenu.name);
            }
            else
            {
                printf("%d:%lld, ", i,(long long)querymenu.value);
            }
        }
    }

    querymenu.id = control->id;
    querymenu.index = control->default_value;

    if (ioctl(fd, VIDIOC_QUERYMENU, &querymenu) == 0)
    {
        if (control->type == V4L2_CTRL_TYPE_MENU)
            printf("Default=%s ", querymenu.name);
        else
            printf("Default=%lld ", (long long)querymenu.value);
    }

    current.id = control->id;

    if (ioctl(fd, VIDIOC_G_CTRL, &current) == 0)
    {
        memset(&querymenu, 0, sizeof(querymenu));
        querymenu.id = control->id;
        querymenu.index = current.value;

        if (ioctl(fd, VIDIOC_QUERYMENU, &querymenu) == 0)
        {
            if (control->type == V4L2_CTRL_TYPE_MENU)
                printf("Current=%s\n", querymenu.name);
            else
                printf("Current=%lld\n",
                       (long long)querymenu.value);
        }
        else
            printf("Current=N/A\n");
    }
    else
        printf("Current=N/A\n");
}

void v4l2_bitmask_display(struct v4l2_query_ext_ctrl *control)
{
    struct v4l2_ext_control ext_current = {0};
    struct v4l2_ext_controls ext_controls = {0};

    ext_current.id = control->id;
    ext_controls.count = 1;
    ext_controls.controls = &ext_current;

    printf("Max=0x%llX Default=0x%llX Current=0x%X\n",(unsigned long long)control->maximum,(unsigned long long)control->default_value,(unsigned int)ext_current.value);
   
}

void v4l2_control_display(struct v4l2_query_ext_ctrl *control)
{
   
    {
        if(control->type == V4L2_CTRL_TYPE_INTEGER )
        {      
            v4l2_integer_display(control);
        }
        
        else if(control->type == V4L2_CTRL_TYPE_BOOLEAN )
        {      
            v4l2_boolean_display(control);
        }
        else if(control->type == V4L2_CTRL_TYPE_MENU || control->type == V4L2_CTRL_TYPE_INTEGER_MENU )
        {      
            v4l2_menu_display(control);
        }
        else if(control->type == V4L2_CTRL_TYPE_BITMASK )
        {      
            v4l2_bitmask_display(control);
        }
        else
        {
            printf("Type=%u Special handling required\n",control->type);
        }
    }
}

int v4l2_control_fetch()
{
    int ch;
    int choice;
    struct v4l2_query_ext_ctrl getcontrol = {0};

    variables.control_index = 0;

    getcontrol.id = V4L2_CTRL_FLAG_NEXT_CTRL;

    printf("\n%-5s %-30s %s\n", "No.", "Control", "Details");

    while (ioctl(fd, VIDIOC_QUERY_EXT_CTRL, &getcontrol) == 0)
    {
        if (V4L2_CTRL_ID2CLASS(getcontrol.id) == variables.selected_category && getcontrol.type != V4L2_CTRL_TYPE_CTRL_CLASS && !(getcontrol.flags & V4L2_CTRL_FLAG_DISABLED))
        {
            printf("%-5d %-30s ",++variables.control_index, getcontrol.name);
            v4l2_control_display(&getcontrol);
            printf("\n");
        }
        getcontrol.id |= V4L2_CTRL_FLAG_NEXT_CTRL;
    }

    if (variables.control_index == 0)
    {
        printf("No controls available in this category.\n");
        return BACK;
    }

    printf("\n%d. Back\n", variables.control_index + 1);
    printf("\nSelect your choice: ");

    if (scanf("%d", &choice) != 1)
    {
        printf("Invalid input\n");
        while ((ch = getchar()) != '\n' && ch != EOF);
        return FAILURE;
    }
    if (choice == variables.control_index + 1)
    {
        return BACK;
    }
    if (choice < 1 || choice > variables.control_index)
    {
        printf("Invalid selection.\n");
        return FAILURE;
    }
    variables.control_index = 0;
    memset(&getcontrol, 0, sizeof(getcontrol));
    getcontrol.id = V4L2_CTRL_FLAG_NEXT_CTRL;

    while (ioctl(fd, VIDIOC_QUERY_EXT_CTRL, &getcontrol) == 0)
    {
        if (V4L2_CTRL_ID2CLASS(getcontrol.id) == variables.selected_category && getcontrol.type != V4L2_CTRL_TYPE_CTRL_CLASS &&!(getcontrol.flags & V4L2_CTRL_FLAG_DISABLED))
        {
            variables.control_index++;

            if (variables.control_index == choice)
            {
                variables.selected_control = getcontrol.id;
                return SUCCESS;
            }
        }

        getcontrol.id |= V4L2_CTRL_FLAG_NEXT_CTRL;
    }

    printf("Unable to find selected control.\n");
    return FAILURE;
}


int v4l2_control_set()
{
    int ch;
    int value;

    struct v4l2_query_ext_ctrl setcontrol = {0};
    struct v4l2_control setvalue = {0};
    struct v4l2_control current = {0};

    setcontrol.id = variables.selected_control;

    if (ioctl(fd, VIDIOC_QUERY_EXT_CTRL, &setcontrol) == -1)
    {
        perror("Control query failed");
        return FAILURE;
    }

    printf("\nCONTROL DETAILS\n");
    printf("Name: %s\n", setcontrol.name);


    v4l2_control_display(&setcontrol);

    if (setcontrol.flags & (V4L2_CTRL_FLAG_DISABLED | V4L2_CTRL_FLAG_READ_ONLY | V4L2_CTRL_FLAG_INACTIVE | V4L2_CTRL_FLAG_GRABBED))
    {
        printf("selected control cannot be modified\n");
        return FAILURE;
    }

    if (setcontrol.type == V4L2_CTRL_TYPE_BITMASK || setcontrol.type == V4L2_CTRL_TYPE_INTEGER64 || setcontrol.type == V4L2_CTRL_TYPE_STRING ||
        setcontrol.type == V4L2_CTRL_TYPE_BUTTON || (setcontrol.flags & V4L2_CTRL_FLAG_HAS_PAYLOAD))
    {
        printf("editing is not supported\n");
        return FAILURE;
    }

    printf("\nenter new value: ");

    if (scanf("%d", &value) != 1)
    {
        printf("Invalid input\n");
        while ((ch = getchar()) != '\n' && ch != EOF);
        return FAILURE;
    }

    if (setcontrol.type == V4L2_CTRL_TYPE_BOOLEAN)
    {
        if (value != 0 && value != 1)
        {
            printf("Enter 0 or 1 only.\n");
            return FAILURE;
        }
    }

    else if (setcontrol.type == V4L2_CTRL_TYPE_MENU || setcontrol.type == V4L2_CTRL_TYPE_INTEGER_MENU)
    {
        struct v4l2_querymenu querymenu = {0};

        querymenu.id = setcontrol.id;
        querymenu.index = value;

        if (value < setcontrol.minimum || value > setcontrol.maximum ||  ioctl(fd, VIDIOC_QUERYMENU, &querymenu) == -1)
        {
            printf("Invalid menu selection.\n");
            return FAILURE;
        }
    }

    else if (setcontrol.type == V4L2_CTRL_TYPE_INTEGER)
    {
        if (value < setcontrol.minimum || value > setcontrol.maximum || setcontrol.step == 0 || ((value - setcontrol.minimum) % setcontrol.step != 0))
        {
            printf("Invalid value\n");
            return FAILURE;
        }
    }
    else
    {
        printf("Unsupported control type.\n");
        return FAILURE;
    }

    setvalue.id = variables.selected_control;
    setvalue.value = value;

    if (ioctl(fd, VIDIOC_S_CTRL, &setvalue) == -1)
    {
        perror("Control update failed");
        return FAILURE;
    }

    current.id = variables.selected_control;
    if (ioctl(fd, VIDIOC_G_CTRL, &current) == -1)
    {
        perror("Unable to read updated value");
        return FAILURE;
    }
    printf("\nControl updated successfully!\n");
    return SUCCESS;
}
